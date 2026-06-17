/******************************************************************************
 * Copyright 2026 The Apollo Authors. All Rights Reserved.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *****************************************************************************/

#include "roadlog/processor/roadlog_runtime_metrics.h"

#include <algorithm>
#include <chrono>
#include <sstream>
#include <utility>
#include <thread>

#include "absl/strings/str_cat.h"
#include "cyber/common/log.h"

namespace apollo {
namespace data {

RoadlogRuntimeMetrics::RoadlogRuntimeMetrics(std::string output_path)
    : output_path_(std::move(output_path)) {}

bool RoadlogRuntimeMetrics::Start() {
  if (!writer_.Open(output_path_)) {
    return false;
  }
  if (!WriteHeader()) {
    writer_.Close();
    return false;
  }
  running_.store(true);
  drain_thread_ = std::thread([this]() { DrainLoop(); });
  return true;
}

void RoadlogRuntimeMetrics::Stop() {
  running_.store(false);
  if (drain_thread_.joinable()) {
    drain_thread_.join();
  }
  writer_.Flush();
  writer_.Close();
}

bool RoadlogRuntimeMetrics::RecordSample(const RoadlogRuntimeSample& sample) {
  sample_count_.fetch_add(1);
  peak_cpu_ratio_.store(std::max(peak_cpu_ratio_.load(), sample.cpu_ratio));
  peak_storage_ratio_.store(
      std::max(peak_storage_ratio_.load(), sample.storage_ratio));
  peak_sync_latency_ns_.store(
      std::max(peak_sync_latency_ns_.load(), sample.sync_latency_ns));
  peak_io_write_bytes_delta_.store(
      std::max(peak_io_write_bytes_delta_.load(),
               sample.io_write_bytes_delta));
  peak_channel_drop_count_.store(
      std::max(peak_channel_drop_count_.load(), sample.channel_drop_count));
  if (!queue_.Push(sample)) {
    AWARN << "roadlog metrics sample dropped because the queue is full";
    return false;
  }
  return true;
}

RoadlogRuntimeMetricsSummary RoadlogRuntimeMetrics::GetSummary() const {
  RoadlogRuntimeMetricsSummary summary;
  summary.sample_count = sample_count_.load();
  summary.peak_cpu_ratio = peak_cpu_ratio_.load();
  summary.peak_storage_ratio = peak_storage_ratio_.load();
  summary.peak_sync_latency_ns = peak_sync_latency_ns_.load();
  summary.peak_io_write_bytes_delta = peak_io_write_bytes_delta_.load();
  summary.peak_channel_drop_count = peak_channel_drop_count_.load();
  return summary;
}

void RoadlogRuntimeMetrics::DrainLoop() {
  while (running_.load() || !queue_.Empty()) {
    RoadlogRuntimeSample sample;
    while (queue_.Pop(&sample)) {
      if (!WriteSampleLine(sample)) {
        AWARN << "roadlog metrics writer failed, dropping further samples";
        running_.store(false);
        RoadlogRuntimeSample dropped_sample;
        while (queue_.Pop(&dropped_sample)) {
        }
        break;
      }
    }
    if (!running_.load() && queue_.Empty()) {
      break;
    }
    writer_.Flush();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
}

bool RoadlogRuntimeMetrics::WriteHeader() {
  return writer_.Append(
      "timestamp_ns,cpu_ratio,storage_ratio,io_write_bytes_delta,"
      "sync_latency_ns,channel_drop_count\n");
}

bool RoadlogRuntimeMetrics::WriteSampleLine(const RoadlogRuntimeSample& sample) {
  std::ostringstream line;
  line << sample.timestamp_ns << "," << sample.cpu_ratio << ","
       << sample.storage_ratio << "," << sample.io_write_bytes_delta << ","
       << sample.sync_latency_ns << "," << sample.channel_drop_count << "\n";
  return writer_.Append(line.str());
}

}  // namespace data
}  // namespace apollo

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

#pragma once

#include <atomic>
#include <cstdint>
#include <string>
#include <thread>

#include "roadlog/common/spsc_ring_buffer.h"
#include "roadlog/processor/roadlog_sequential_writer.h"

namespace apollo {
namespace data {

struct RoadlogRuntimeSample {
  uint64_t timestamp_ns = 0;
  double cpu_ratio = 0.0;
  double storage_ratio = 0.0;
  uint64_t io_write_bytes_delta = 0;
  uint64_t sync_latency_ns = 0;
  uint64_t channel_drop_count = 0;
};

struct RoadlogRuntimeMetricsSummary {
  uint64_t sample_count = 0;
  double peak_cpu_ratio = 0.0;
  double peak_storage_ratio = 0.0;
  uint64_t peak_sync_latency_ns = 0;
  uint64_t peak_io_write_bytes_delta = 0;
  uint64_t peak_channel_drop_count = 0;
};

class RoadlogRuntimeMetrics {
 public:
  explicit RoadlogRuntimeMetrics(std::string output_path);

  bool Start();
  void Stop();
  bool RecordSample(const RoadlogRuntimeSample& sample);
  RoadlogRuntimeMetricsSummary GetSummary() const;

 private:
  void DrainLoop();
  bool WriteHeader();
  bool WriteSampleLine(const RoadlogRuntimeSample& sample);

  std::string output_path_;
  RoadlogSequentialWriter writer_;
  std::thread drain_thread_;
  std::atomic<bool> running_{false};
  SpscRingBuffer<RoadlogRuntimeSample, 1024> queue_;
  mutable std::atomic<uint64_t> sample_count_{0};
  mutable std::atomic<uint64_t> peak_sync_latency_ns_{0};
  mutable std::atomic<uint64_t> peak_io_write_bytes_delta_{0};
  mutable std::atomic<uint64_t> peak_channel_drop_count_{0};
  mutable std::atomic<double> peak_cpu_ratio_{0.0};
  mutable std::atomic<double> peak_storage_ratio_{0.0};
};

}  // namespace data
}  // namespace apollo

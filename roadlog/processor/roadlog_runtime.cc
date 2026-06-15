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

#include "roadlog/processor/roadlog_runtime.h"

#include <unistd.h>

#include <chrono>
#include <thread>

#include "absl/strings/str_cat.h"

#include "cyber/common/file.h"
#include "cyber/common/log.h"
#include "cyber/init.h"
#include "roadlog/topic_gflags.h"

using Time = ::apollo::cyber::Time;

namespace apollo {
namespace data {

namespace {

using apollo::common::Header;
using cyber::CreateNode;
using cyber::common::EnsureDirectory;
using cyber::common::RemoveAllFiles;

}  // namespace

RoadlogRuntime::RoadlogRuntime(const std::string& roadlog_root_dir)
    : layout_(BuildRoadlogLayout(roadlog_root_dir)),
      recording_service_(layout_),
      segment_manager_(layout_),
      export_scheduler_(&trigger_manager_, &segment_manager_, &event_manager_,
                        &event_exporter_),
      lifecycle_coordinator_(std::chrono::milliseconds(1000),
                             std::chrono::milliseconds(3000)) {}

bool RoadlogRuntime::Init(const SmartRecordTrigger& trigger_conf) {
  if (layout_.root_dir.empty()) {
    AERROR << "roadlog_root_dir is required";
    return false;
  }
  if (!PrepareRuntimeDirectories()) {
    return false;
  }

  cyber::Init("smart_recorder");
  smart_recorder_node_ = CreateNode(absl::StrCat("smart_recorder_", getpid()));
  if (smart_recorder_node_ == nullptr) {
    AERROR << "create smart recorder node failed: " << getpid();
    return false;
  }
  recorder_status_writer_ =
      smart_recorder_node_->CreateWriter<SmartRecorderStatus>(
          FLAGS_recorder_status_topic);

  segment_manager_.ConfigureRetention(
      static_cast<uint32_t>(std::max(1, trigger_conf.ring_segment_count())));
  if (!trigger_manager_.Init(trigger_conf, smart_recorder_node_)) {
    return false;
  }
  if (!recording_service_.Init(trigger_conf,
                               trigger_manager_.GetRequiredChannels())) {
    return false;
  }
  return true;
}

bool RoadlogRuntime::Run() {
  if (!recording_service_.Start()) {
    AERROR << "smart recorder failed to start recorder";
    return false;
  }
  PublishStatus(RecordingState::RECORDING, "smart recorder started");
  AINFO << "SmartRecorder is recording...";
  lifecycle_coordinator_.Start();
  monitor_thread_ =
      std::make_shared<std::thread>([this]() { this->MonitorStatus(); });
  while (!cyber::IsShutdown() && !lifecycle_coordinator_.IsTerminating()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
  }
  lifecycle_coordinator_.RequestTerminate();
  if (monitor_thread_ != nullptr && monitor_thread_->joinable()) {
    monitor_thread_->join();
    monitor_thread_ = nullptr;
  }
  PublishStatus(RecordingState::STOPPED, "smart recorder stopped");
  AINFO << "SmartRecorder is stopped";
  return true;
}

bool RoadlogRuntime::PrepareRuntimeDirectories() const {
  if (!EnsureDirectory(layout_.root_dir) ||
      !EnsureDirectory(layout_.ring_dir) ||
      !EnsureDirectory(layout_.events_dir) ||
      !EnsureDirectory(layout_.meta_dir)) {
    AERROR << "unable to initialize roadlog directories under "
           << layout_.root_dir;
    return false;
  }
  if (!RemoveAllFiles(layout_.ring_dir) || !RemoveAllFiles(layout_.meta_dir)) {
    AERROR << "unable to clean roadlog runtime directories under "
           << layout_.root_dir;
    return false;
  }
  return true;
}

void RoadlogRuntime::MonitorStatus() {
  while (!cyber::IsShutdown() && !lifecycle_coordinator_.IsTerminating()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    const auto now = std::chrono::steady_clock::now();
    if (lifecycle_coordinator_.ShouldTickPassiveTriggers(now)) {
      trigger_manager_.TickPassiveTriggers();
    }
    if (lifecycle_coordinator_.ShouldPublishRecordingStatus(now)) {
      PublishStatus(RecordingState::RECORDING, "smart recorder recording");
    }
    if (!SyncState(false)) {
      lifecycle_coordinator_.RequestTerminate();
      break;
    }
  }
  lifecycle_coordinator_.RequestTerminate();
  recording_service_.Stop();
  SyncState(true);
}

bool RoadlogRuntime::SyncState(const bool shutting_down) {
  const uint64_t current_time = Time::Now().ToNanosecond();
  return export_scheduler_.Sync(current_time, shutting_down, layout_.events_dir);
}

void RoadlogRuntime::PublishStatus(const RecordingState state,
                                   const std::string& message) const {
  SmartRecorderStatus status;
  Header* status_headerpb = status.mutable_header();
  status_headerpb->set_timestamp_sec(Time::Now().ToSecond());
  status.set_recording_state(state);
  status.set_state_message(message);
  recorder_status_writer_->Write(status);
}

}  // namespace data
}  // namespace apollo

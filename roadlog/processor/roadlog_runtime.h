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

#include <memory>
#include <string>
#include <thread>
#include <cstdint>

#include "roadlog/proto/smart_recorder_status.pb.h"
#include "roadlog/proto/smart_recorder_triggers.pb.h"

#include "cyber/cyber.h"
#include "roadlog/common/roadlog_layout.h"
#include "roadlog/processor/roadlog_export_scheduler.h"
#include "roadlog/processor/roadlog_event_exporter.h"
#include "roadlog/processor/roadlog_event_manager.h"
#include "roadlog/processor/roadlog_lifecycle_coordinator.h"
#include "roadlog/processor/roadlog_recording_service.h"
#include "roadlog/processor/roadlog_runtime_metrics.h"
#include "roadlog/processor/roadlog_segment_manager.h"
#include "roadlog/processor/roadlog_trigger_manager.h"

namespace apollo {
namespace data {

class RoadlogRuntime {
 public:
  explicit RoadlogRuntime(const std::string& roadlog_root_dir);

  bool Init(const SmartRecordTrigger& trigger_conf);
  bool Run();

 private:
  enum class ProtectionMode {
    kNormal = 0,
    kDegraded = 1,
    kProtect = 2,
  };

  bool PrepareRuntimeDirectories() const;
  bool ApplyThreadIsolation(const SmartRecordTrigger& trigger_conf) const;
  void UpdateRuntimeProtection(const SmartRecordTrigger& trigger_conf);
  bool InitMetrics();
  void StopMetrics();
  bool ReadProcessWriteBytes(uint64_t* value) const;
  void MarkRuntimeFailure(const std::string& reason);
  void MonitorStatus();
  bool SyncState(bool shutting_down);
  void PublishStatus(RecordingState state, const std::string& message) const;
  static uint64_t HzToPeriodMs(double hz, uint64_t fallback_ms);
  bool PromoteProtectionMode(ProtectionMode mode, const std::string& reason);

  RoadlogLayout layout_;
  SmartRecordTrigger trigger_conf_;
  RoadlogRecordingService recording_service_;
  RoadlogTriggerManager trigger_manager_;
  RoadlogSegmentManager segment_manager_;
  RoadlogEventManager event_manager_;
  RoadlogEventExporter event_exporter_;
  RoadlogExportScheduler export_scheduler_;
  RoadlogLifecycleCoordinator lifecycle_coordinator_;
  RoadlogRuntimeMetrics metrics_;
  std::shared_ptr<cyber::Node> smart_recorder_node_ = nullptr;
  std::shared_ptr<cyber::Writer<SmartRecorderStatus>> recorder_status_writer_ =
      nullptr;
  std::shared_ptr<std::thread> monitor_thread_ = nullptr;

  ProtectionMode protection_mode_ = ProtectionMode::kNormal;
  double storage_pause_p2_ratio_ = 0.90;
  double storage_resume_p2_ratio_ = 0.80;
  double cpu_overload_ratio_ = 0.95;
  double cpu_recover_ratio_ = 0.80;
  uint64_t normal_passive_period_ms_ = 100;
  uint64_t degraded_passive_period_ms_ = 500;
  uint64_t last_write_bytes_ = 0;
  bool runtime_failed_ = false;
  std::string runtime_failure_reason_;
};

}  // namespace data
}  // namespace apollo

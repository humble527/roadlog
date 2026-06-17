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

#include <sched.h>
#include <sys/resource.h>
#include <sys/statvfs.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <thread>

#include "absl/strings/str_cat.h"

#include "cyber/common/file.h"
#include "cyber/common/log.h"
#include "cyber/init.h"
#include "roadlog/processor/roadlog_release_gate.h"
#include "roadlog/topic_gflags.h"

using Time = ::apollo::cyber::Time;

namespace apollo {
namespace data {

namespace {

using apollo::common::Header;
using cyber::CreateNode;
using cyber::common::EnsureDirectory;
using cyber::common::RemoveAllFiles;

double ClampRatio(const double value) {
  return value < 0.0 ? 0.0 : (value > 1.0 ? 1.0 : value);
}

double ReadStorageUsageRatio(const std::string& path) {
  struct statvfs fs{};
  if (statvfs(path.c_str(), &fs) != 0 || fs.f_blocks == 0) {
    return 0.0;
  }
  const auto used = static_cast<long double>(fs.f_blocks - fs.f_bavail);
  return static_cast<double>(used / static_cast<long double>(fs.f_blocks));
}

double ReadSystemCpuUsageRatio() {
  static uint64_t last_total = 0;
  static uint64_t last_idle = 0;

  std::ifstream stat("/proc/stat");
  std::string cpu;
  uint64_t user = 0;
  uint64_t nice = 0;
  uint64_t system = 0;
  uint64_t idle = 0;
  uint64_t iowait = 0;
  uint64_t irq = 0;
  uint64_t softirq = 0;
  uint64_t steal = 0;
  if (!(stat >> cpu >> user >> nice >> system >> idle >> iowait >> irq >>
        softirq >> steal) ||
      cpu != "cpu") {
    return 0.0;
  }
  const uint64_t total =
      user + nice + system + idle + iowait + irq + softirq + steal;
  const uint64_t idle_all = idle + iowait;
  if (last_total == 0 || total <= last_total || idle_all < last_idle) {
    last_total = total;
    last_idle = idle_all;
    return 0.0;
  }
  const uint64_t total_delta = total - last_total;
  const uint64_t idle_delta = idle_all - last_idle;
  last_total = total;
  last_idle = idle_all;
  if (total_delta == 0) {
    return 0.0;
  }
  return ClampRatio(1.0 - static_cast<double>(idle_delta) /
                              static_cast<double>(total_delta));
}

bool ReadProcessWriteBytesFromPath(const std::string& path, uint64_t* value) {
  if (value == nullptr) {
    return false;
  }
  std::ifstream io(path);
  if (!io) {
    return false;
  }
  std::string key;
  uint64_t current = 0;
  while (io >> key >> current) {
    if (key == "write_bytes:") {
      *value = current;
      return true;
    }
  }
  return false;
}

bool AttachProcessToCgroup(const std::string& cgroup_path, const pid_t pid) {
  if (cgroup_path.empty()) {
    return true;
  }
  std::ofstream cgroup_procs(absl::StrCat(cgroup_path, "/cgroup.procs"));
  if (!cgroup_procs.is_open()) {
    return false;
  }
  cgroup_procs << pid;
  return cgroup_procs.good();
}

}  // namespace

RoadlogRuntime::RoadlogRuntime(const std::string& roadlog_root_dir)
    : layout_(BuildRoadlogLayout(roadlog_root_dir)),
      recording_service_(layout_),
      segment_manager_(layout_),
      export_scheduler_(&trigger_manager_, &segment_manager_, &event_manager_,
                        &event_exporter_),
      lifecycle_coordinator_(std::chrono::milliseconds(100),
                             std::chrono::milliseconds(3000)),
      metrics_(absl::StrCat(layout_.meta_dir, "/runtime_metrics.csv")) {}

bool RoadlogRuntime::Init(const SmartRecordTrigger& trigger_conf) {
  trigger_conf_ = trigger_conf;
  if (layout_.root_dir.empty()) {
    AERROR << "roadlog_root_dir is required";
    return false;
  }
  std::string gate_error;
  if (!RoadlogReleaseGate::ValidateConfig(trigger_conf_, &gate_error)) {
    AERROR << "roadlog release gate rejected config: " << gate_error;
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
  if (!ApplyThreadIsolation(trigger_conf_)) {
    return false;
  }
  UpdateRuntimeProtection(trigger_conf_);
  if (!InitMetrics()) {
    return false;
  }
  lifecycle_coordinator_.SetPassiveTriggerPeriod(
      std::chrono::milliseconds(normal_passive_period_ms_));
  trigger_manager_.SetDropBackgroundTriggers(false);
  event_manager_.SetDropBackgroundEvents(false);
  event_manager_.SetDynamicSlicePolicy(1.2, 1.0, 1.0);

  segment_manager_.ConfigureRetention(
      static_cast<uint32_t>(std::max(1, trigger_conf.ring_segment_count())));
  if (!trigger_manager_.Init(trigger_conf, smart_recorder_node_)) {
    StopMetrics();
    return false;
  }
  if (!recording_service_.Init(trigger_conf,
                               trigger_manager_.GetRequiredChannels())) {
    StopMetrics();
    return false;
  }
  return true;
}

bool RoadlogRuntime::Run() {
  if (!recording_service_.Start()) {
    AERROR << "smart recorder failed to start recorder";
    StopMetrics();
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
  StopMetrics();
  std::string gate_error;
  if (!RoadlogReleaseGate::ValidateMetrics(metrics_.GetSummary(), trigger_conf_,
                                           &gate_error)) {
    AWARN << "roadlog pressure gate warning: " << gate_error;
    MarkRuntimeFailure(gate_error);
  }
  PublishStatus(RecordingState::STOPPED, "smart recorder stopped");
  AINFO << "SmartRecorder is stopped";
  if (runtime_failed_) {
    AERROR << "smart recorder runtime failed: " << runtime_failure_reason_;
  }
  return !runtime_failed_;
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

bool RoadlogRuntime::ApplyThreadIsolation(
    const SmartRecordTrigger& trigger_conf) const {
  if (!trigger_conf.has_runtime_protection() ||
      !trigger_conf.runtime_protection().enable_thread_isolation()) {
    return true;
  }
  const auto& policy = trigger_conf.runtime_protection();
  if (setpriority(PRIO_PROCESS, 0, policy.process_nice()) != 0) {
    AWARN << "failed to set process nice value to " << policy.process_nice();
  }
  int scheduling_policy = SCHED_BATCH;
#ifdef SCHED_IDLE
  if (policy.prefer_sched_idle()) {
    scheduling_policy = SCHED_IDLE;
  }
#endif
  sched_param scheduling_param{};
  if (sched_setscheduler(0, scheduling_policy, &scheduling_param) != 0) {
    AWARN << "failed to set scheduler policy for isolation: "
          << scheduling_policy;
  }
  for (const auto& cgroup_path : policy.cgroup_paths()) {
    if (!AttachProcessToCgroup(cgroup_path, getpid())) {
      AWARN << "failed to attach process to cgroup path: " << cgroup_path;
    }
  }
  return true;
}

bool RoadlogRuntime::InitMetrics() {
  if (!metrics_.Start()) {
    AERROR << "failed to start roadlog runtime metrics";
    return false;
  }
  return true;
}

void RoadlogRuntime::StopMetrics() {
  metrics_.Stop();
}

bool RoadlogRuntime::ReadProcessWriteBytes(uint64_t* value) const {
  return ReadProcessWriteBytesFromPath("/proc/self/io", value);
}

void RoadlogRuntime::MarkRuntimeFailure(const std::string& reason) {
  runtime_failed_ = true;
  runtime_failure_reason_ = reason;
}

void RoadlogRuntime::UpdateRuntimeProtection(
    const SmartRecordTrigger& trigger_conf) {
  if (!trigger_conf.has_runtime_protection()) {
    return;
  }
  const auto& policy = trigger_conf.runtime_protection();
  storage_pause_p2_ratio_ = ClampRatio(policy.storage_pause_p2_ratio());
  storage_resume_p2_ratio_ = ClampRatio(policy.storage_resume_p2_ratio());
  cpu_overload_ratio_ = ClampRatio(policy.cpu_overload_ratio());
  cpu_recover_ratio_ = ClampRatio(policy.cpu_recover_ratio());
  normal_passive_period_ms_ =
      HzToPeriodMs(policy.normal_passive_trigger_hz(), 100);
  degraded_passive_period_ms_ =
      HzToPeriodMs(policy.degraded_passive_trigger_hz(), 500);
}

void RoadlogRuntime::MonitorStatus() {
  while (!cyber::IsShutdown() && !lifecycle_coordinator_.IsTerminating()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    const double storage_ratio = ReadStorageUsageRatio(layout_.root_dir);
    const double cpu_ratio = ReadSystemCpuUsageRatio();
    if (storage_ratio >= storage_pause_p2_ratio_) {
      PromoteProtectionMode(
          ProtectionMode::kProtect,
          absl::StrCat("ERR_STORAGE_PRESSURE usage=", storage_ratio));
    } else if (protection_mode_ == ProtectionMode::kProtect &&
               storage_ratio > storage_resume_p2_ratio_) {
      // Stay in protect mode before crossing the recovery threshold.
    } else if (cpu_ratio >= cpu_overload_ratio_) {
      PromoteProtectionMode(
          ProtectionMode::kDegraded,
          absl::StrCat("CPU overload ratio=", cpu_ratio));
    } else if (protection_mode_ == ProtectionMode::kDegraded &&
               cpu_ratio > cpu_recover_ratio_) {
      // Keep degraded mode until cpu recovers.
    } else {
      PromoteProtectionMode(ProtectionMode::kNormal, "runtime recovered");
    }
    const auto now = std::chrono::steady_clock::now();
    if (lifecycle_coordinator_.ShouldTickPassiveTriggers(now)) {
      trigger_manager_.TickPassiveTriggers();
    }
    if (lifecycle_coordinator_.ShouldPublishRecordingStatus(now)) {
      PublishStatus(RecordingState::RECORDING, "smart recorder recording");
    }
    const auto sync_begin = std::chrono::steady_clock::now();
    if (!SyncState(false)) {
      MarkRuntimeFailure("export sync failed");
      lifecycle_coordinator_.RequestTerminate();
      break;
    }
    const auto sync_latency_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
                                     std::chrono::steady_clock::now() -
                                     sync_begin)
                                     .count();
    uint64_t current_write_bytes = 0;
    uint64_t io_write_bytes_delta = 0;
    if (ReadProcessWriteBytes(&current_write_bytes)) {
      io_write_bytes_delta =
          last_write_bytes_ == 0 || current_write_bytes < last_write_bytes_
              ? 0
              : current_write_bytes - last_write_bytes_;
      last_write_bytes_ = current_write_bytes;
    }
    metrics_.RecordSample({Time::Now().ToNanosecond(), cpu_ratio, storage_ratio,
                           io_write_bytes_delta,
                           static_cast<uint64_t>(sync_latency_ns),
                           trigger_manager_.GetDroppedTriggerCount()});
  }
  lifecycle_coordinator_.RequestTerminate();
  recording_service_.Stop();
  if (!SyncState(true)) {
    MarkRuntimeFailure("final sync failed");
  }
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

uint64_t RoadlogRuntime::HzToPeriodMs(const double hz, const uint64_t fallback_ms) {
  if (hz <= 0.0) {
    return fallback_ms;
  }
  const auto period = static_cast<uint64_t>(1000.0 / hz);
  return std::max<uint64_t>(1, period);
}

bool RoadlogRuntime::PromoteProtectionMode(const ProtectionMode mode,
                                           const std::string& reason) {
  if (mode == protection_mode_) {
    return false;
  }
  protection_mode_ = mode;
  switch (protection_mode_) {
    case ProtectionMode::kNormal:
      lifecycle_coordinator_.SetPassiveTriggerPeriod(
          std::chrono::milliseconds(normal_passive_period_ms_));
      trigger_manager_.SetDropBackgroundTriggers(false);
      event_manager_.SetDropBackgroundEvents(false);
      event_manager_.SetDynamicSlicePolicy(1.2, 1.0, 1.0);
      AINFO << "roadlog protection mode NORMAL: " << reason;
      break;
    case ProtectionMode::kDegraded:
      lifecycle_coordinator_.SetPassiveTriggerPeriod(
          std::chrono::milliseconds(degraded_passive_period_ms_));
      trigger_manager_.SetDropBackgroundTriggers(false);
      event_manager_.SetDropBackgroundEvents(false);
      event_manager_.SetDynamicSlicePolicy(1.2, 1.0, 0.6);
      AWARN << "roadlog protection mode DEGRADED: " << reason;
      break;
    case ProtectionMode::kProtect:
      lifecycle_coordinator_.SetPassiveTriggerPeriod(
          std::chrono::milliseconds(degraded_passive_period_ms_));
      trigger_manager_.SetDropBackgroundTriggers(true);
      trigger_manager_.PurgePendingBackgroundTriggers();
      event_manager_.SetDropBackgroundEvents(true);
      event_manager_.SetDynamicSlicePolicy(1.5, 1.0, 0.0);
      AWARN << "roadlog protection mode PROTECT: " << reason;
      break;
  }
  return true;
}

}  // namespace data
}  // namespace apollo

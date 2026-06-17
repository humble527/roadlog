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

#include <cstdint>
#include <string>

#include "roadlog/proto/smart_recorder_triggers.pb.h"
#include "roadlog/processor/roadlog_runtime_metrics.h"

namespace apollo {
namespace data {

class RoadlogReleaseGate {
 public:
  static bool ValidateConfig(const SmartRecordTrigger& trigger_conf,
                             std::string* error) {
    if (!trigger_conf.has_runtime_protection()) {
      return true;
    }
    const auto& policy = trigger_conf.runtime_protection();
    const auto in_unit_interval = [](const double value) {
      return value >= 0.0 && value <= 1.0;
    };
    if (!in_unit_interval(policy.storage_pause_p2_ratio()) ||
        !in_unit_interval(policy.storage_resume_p2_ratio()) ||
        !in_unit_interval(policy.cpu_overload_ratio()) ||
        !in_unit_interval(policy.cpu_recover_ratio())) {
      if (error != nullptr) {
        *error = "protection ratios must be within [0, 1]";
      }
      return false;
    }
    if (policy.storage_resume_p2_ratio() >= policy.storage_pause_p2_ratio()) {
      if (error != nullptr) {
        *error = "storage_resume_p2_ratio must be lower than "
                 "storage_pause_p2_ratio";
      }
      return false;
    }
    if (policy.cpu_recover_ratio() >= policy.cpu_overload_ratio()) {
      if (error != nullptr) {
        *error = "cpu_recover_ratio must be lower than cpu_overload_ratio";
      }
      return false;
    }
    if (policy.normal_passive_trigger_hz() <= 0.0 ||
        policy.degraded_passive_trigger_hz() <= 0.0 ||
        policy.degraded_passive_trigger_hz() >
            policy.normal_passive_trigger_hz()) {
      if (error != nullptr) {
        *error = "passive trigger frequencies must be positive and degraded "
                 "must not exceed normal";
      }
      return false;
    }
    return true;
  }

  static bool ValidateMetrics(const RoadlogRuntimeMetricsSummary& summary,
                              const SmartRecordTrigger& trigger_conf,
                              std::string* error) {
    if (!trigger_conf.has_runtime_protection()) {
      return true;
    }
    const auto& policy = trigger_conf.runtime_protection();
    if (summary.peak_cpu_ratio > policy.cpu_overload_ratio()) {
      if (error != nullptr) {
        *error = "CPU pressure gate failed";
      }
      return false;
    }
    if (summary.peak_storage_ratio > policy.storage_pause_p2_ratio()) {
      if (error != nullptr) {
        *error = "storage pressure gate failed";
      }
      return false;
    }
    if (summary.peak_sync_latency_ns > 200000000ULL) {
      if (error != nullptr) {
        *error = "sync latency gate failed";
      }
      return false;
    }
    return true;
  }
};

}  // namespace data
}  // namespace apollo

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

#include "roadlog/processor/roadlog_lifecycle_coordinator.h"

namespace apollo {
namespace data {

RoadlogLifecycleCoordinator::RoadlogLifecycleCoordinator(
    const std::chrono::milliseconds passive_trigger_period,
    const std::chrono::milliseconds status_period)
    : passive_trigger_period_(passive_trigger_period),
      status_period_(status_period) {}

void RoadlogLifecycleCoordinator::Start() {
  const auto now = std::chrono::steady_clock::now();
  next_passive_tick_ = now + passive_trigger_period_;
  next_status_tick_ = now + status_period_;
  terminating_.store(false);
}

void RoadlogLifecycleCoordinator::RequestTerminate() {
  terminating_.store(true);
}

bool RoadlogLifecycleCoordinator::IsTerminating() const {
  return terminating_.load();
}

void RoadlogLifecycleCoordinator::SetPassiveTriggerPeriod(
    const std::chrono::milliseconds passive_trigger_period) {
  passive_trigger_period_ = passive_trigger_period;
  next_passive_tick_ = std::chrono::steady_clock::now() + passive_trigger_period_;
}

bool RoadlogLifecycleCoordinator::ShouldTickPassiveTriggers(
    const std::chrono::steady_clock::time_point now) {
  if (now < next_passive_tick_) {
    return false;
  }
  next_passive_tick_ = now + passive_trigger_period_;
  return true;
}

bool RoadlogLifecycleCoordinator::ShouldPublishRecordingStatus(
    const std::chrono::steady_clock::time_point now) {
  if (now < next_status_tick_) {
    return false;
  }
  next_status_tick_ = now + status_period_;
  return true;
}

}  // namespace data
}  // namespace apollo

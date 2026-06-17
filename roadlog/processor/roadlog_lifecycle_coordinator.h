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
#include <chrono>

namespace apollo {
namespace data {

class RoadlogLifecycleCoordinator {
 public:
  RoadlogLifecycleCoordinator(std::chrono::milliseconds passive_trigger_period,
                              std::chrono::milliseconds status_period);

  void Start();
  void RequestTerminate();
  bool IsTerminating() const;

  void SetPassiveTriggerPeriod(std::chrono::milliseconds passive_trigger_period);
  bool ShouldTickPassiveTriggers(std::chrono::steady_clock::time_point now);
  bool ShouldPublishRecordingStatus(std::chrono::steady_clock::time_point now);

 private:
  std::chrono::milliseconds passive_trigger_period_;
  std::chrono::milliseconds status_period_;
  std::chrono::steady_clock::time_point next_passive_tick_;
  std::chrono::steady_clock::time_point next_status_tick_;
  std::atomic<bool> terminating_{false};
};

}  // namespace data
}  // namespace apollo

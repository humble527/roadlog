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

#include "roadlog/triggers/trigger_registry.h"

#include "roadlog/triggers/drive_event_trigger.h"
#include "roadlog/triggers/emergency_mode_trigger.h"
#include "roadlog/triggers/hard_brake_trigger.h"
#include "roadlog/triggers/regular_interval_trigger.h"
#include "roadlog/triggers/swerve_trigger.h"

namespace apollo {
namespace data {

std::vector<std::unique_ptr<TriggerBase>> CreateDefaultTriggers() {
  std::vector<std::unique_ptr<TriggerBase>> triggers;
  triggers.emplace_back(std::make_unique<DriveEventTrigger>());
  triggers.emplace_back(std::make_unique<EmergencyModeTrigger>());
  triggers.emplace_back(std::make_unique<HardBrakeTrigger>());
  triggers.emplace_back(std::make_unique<RegularIntervalTrigger>());
  triggers.emplace_back(std::make_unique<SwerveTrigger>());
  return triggers;
}

}  // namespace data
}  // namespace apollo

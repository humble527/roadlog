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

#include "roadlog/processor/roadlog_export_scheduler.h"

#include "cyber/common/log.h"
#include "roadlog/processor/roadlog_event_exporter.h"
#include "roadlog/processor/roadlog_event_manager.h"
#include "roadlog/processor/roadlog_runtime_types.h"
#include "roadlog/processor/roadlog_segment_manager.h"
#include "roadlog/processor/roadlog_trigger_manager.h"

namespace apollo {
namespace data {

RoadlogExportScheduler::RoadlogExportScheduler(
    RoadlogTriggerManager* trigger_manager, RoadlogSegmentManager* segment_manager,
    RoadlogEventManager* event_manager,
    const RoadlogEventExporter* event_exporter)
    : trigger_manager_(trigger_manager),
      segment_manager_(segment_manager),
      event_manager_(event_manager),
      event_exporter_(event_exporter) {}

bool RoadlogExportScheduler::Sync(const uint64_t current_time,
                                  const bool shutting_down,
                                  const std::string& events_dir) const {
  if (trigger_manager_ == nullptr || segment_manager_ == nullptr ||
      event_manager_ == nullptr || event_exporter_ == nullptr) {
    AERROR << "roadlog export scheduler has null dependency";
    return false;
  }

  segment_manager_->RefreshSegments();
  event_manager_->RegisterTriggers(trigger_manager_->DrainPendingEvents(),
                                   segment_manager_);
  event_manager_->RefreshPinnedSegments(segment_manager_);

  RoadlogEventExportPlan plan;
  while (event_manager_->PrepareExportPlan(current_time, shutting_down, events_dir,
                                           *segment_manager_, &plan)) {
    const bool exported = event_exporter_->Export(plan);
    event_manager_->RegisterTriggers(trigger_manager_->DrainPendingEvents(),
                                     segment_manager_);
    event_manager_->FinalizeExport(plan, exported, segment_manager_);
    if (!exported) {
      return false;
    }
    plan = RoadlogEventExportPlan();
  }

  if (segment_manager_->CleanupExpired()) {
    AWARN << "roadlog source ring is full because all old segments are pinned";
  }
  return true;
}

}  // namespace data
}  // namespace apollo

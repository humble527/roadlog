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

#include <deque>
#include <cstdint>
#include <atomic>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include "roadlog/proto/smart_recorder_triggers.pb.h"

#include "cyber/cyber.h"
#include "roadlog/triggers/trigger_base.h"

namespace apollo {
namespace data {

class RoadlogTriggerManager {
 public:
  bool Init(const SmartRecordTrigger& trigger_conf,
            const std::shared_ptr<apollo::cyber::Node>& node);
  void TickPassiveTriggers();
  std::deque<TriggerEvent> DrainPendingEvents();
  std::set<std::string> GetRequiredChannels() const;
  void SetDropBackgroundTriggers(bool drop_background_triggers);
  void PurgePendingBackgroundTriggers();
  uint64_t GetDroppedTriggerCount() const;

 private:
  struct ChannelGuardState {
    uint64_t last_received_time = 0;
    uint64_t last_forwarded_time = 0;
    uint64_t lock_until_time = 0;
    uint64_t last_warn_time = 0;
  };

  bool InitTriggers(const SmartRecordTrigger& trigger_conf);
  bool InitTriggerReaders();
  void LoadChannelFrequencyGuard(const SmartRecordTrigger& trigger_conf);
  bool ShouldDropMessageForChannel(const std::string& channel_name,
                                   uint64_t now);
  void HandleTriggerMessage(
      const std::string& channel_name,
      const std::shared_ptr<apollo::cyber::message::RawMessage>& message);
  void HandleTriggerEvent(const TriggerEvent& trigger_event);

  std::shared_ptr<apollo::cyber::Node> node_ = nullptr;
  std::vector<std::unique_ptr<TriggerBase>> triggers_;
  std::vector<std::shared_ptr<apollo::cyber::ReaderBase>> trigger_readers_;
  std::unordered_map<std::string, std::vector<TriggerBase*>> channel_triggers_;
  std::vector<TriggerBase*> passive_triggers_;
  std::mutex trigger_mutex_;
  std::mutex event_mutex_;
  std::deque<TriggerEvent> pending_trigger_events_;
  std::unordered_map<std::string, ChannelGuardState> channel_guard_state_;
  bool drop_background_triggers_ = false;
  uint64_t anomaly_min_interval_ns_ = 5000000ULL;
  uint64_t anomaly_lock_duration_ns_ = 10ULL * 1000000000ULL;
  uint64_t safety_min_interval_ns_ = 100000000ULL;
  std::atomic<uint64_t> guarded_drop_count_{0};
  std::atomic<uint64_t> background_drop_count_{0};
};

}  // namespace data
}  // namespace apollo

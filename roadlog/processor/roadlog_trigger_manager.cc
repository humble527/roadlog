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

#include "roadlog/processor/roadlog_trigger_manager.h"

#include <algorithm>

#include "cyber/common/log.h"
#include "cyber/message/raw_message.h"
#include "cyber/record/record_message.h"
#include "cyber/time/time.h"
#include "roadlog/triggers/trigger_registry.h"

namespace apollo {
namespace data {

using apollo::cyber::Time;
using apollo::cyber::message::RawMessage;
using apollo::cyber::record::RecordMessage;

bool RoadlogTriggerManager::Init(
    const SmartRecordTrigger& trigger_conf,
    const std::shared_ptr<apollo::cyber::Node>& node) {
  node_ = node;
  if (node_ == nullptr) {
    AERROR << "smart recorder node must not be null";
    return false;
  }
  LoadChannelFrequencyGuard(trigger_conf);
  return InitTriggers(trigger_conf) && InitTriggerReaders();
}

bool RoadlogTriggerManager::InitTriggers(
    const SmartRecordTrigger& trigger_conf) {
  TriggerBase::TriggerEventHandler event_handler =
      [this](const TriggerEvent& trigger_event) {
        HandleTriggerEvent(trigger_event);
      };

  triggers_ = CreateDefaultTriggers();
  for (auto& trigger : triggers_) {
    if (!trigger->Init(trigger_conf, event_handler)) {
      AERROR << "unable to initiate trigger " << trigger->GetTriggerName();
      return false;
    }
  }
  return true;
}

bool RoadlogTriggerManager::InitTriggerReaders() {
  channel_triggers_.clear();
  passive_triggers_.clear();
  trigger_readers_.clear();
  for (const auto& trigger : triggers_) {
    if (!trigger->IsEnabled()) {
      continue;
    }
    const auto channels = trigger->GetObservedChannels();
    if (channels.empty()) {
      passive_triggers_.push_back(trigger.get());
      continue;
    }
    for (const auto& channel : channels) {
      if (!channel.empty()) {
        channel_triggers_[channel].push_back(trigger.get());
      }
    }
  }

  for (const auto& channel_and_triggers : channel_triggers_) {
    apollo::cyber::ReaderConfig config;
    config.channel_name = channel_and_triggers.first;
    config.pending_queue_size = 10;
    auto reader = node_->CreateReader<RawMessage>(
        config, [this, channel_name = channel_and_triggers.first](
                    const std::shared_ptr<RawMessage>& message) {
          HandleTriggerMessage(channel_name, message);
        });
    if (reader == nullptr) {
      AERROR << "failed to create trigger reader for "
             << channel_and_triggers.first;
      return false;
    }
    trigger_readers_.push_back(reader);
  }
  return true;
}

void RoadlogTriggerManager::TickPassiveTriggers() {
  if (passive_triggers_.empty()) {
    return;
  }
  RecordMessage tick;
  tick.time = Time::Now().ToNanosecond();
  std::lock_guard<std::mutex> lock(trigger_mutex_);
  for (auto* trigger : passive_triggers_) {
    if (drop_background_triggers_ && trigger->IsBackgroundTrigger()) {
      continue;
    }
    trigger->Pull(tick);
  }
}

std::deque<TriggerEvent> RoadlogTriggerManager::DrainPendingEvents() {
  std::deque<TriggerEvent> pending_events;
  std::lock_guard<std::mutex> lock(event_mutex_);
  pending_events.swap(pending_trigger_events_);
  return pending_events;
}

std::set<std::string> RoadlogTriggerManager::GetRequiredChannels() const {
  std::set<std::string> channels;
  for (const auto& trigger : triggers_) {
    if (!trigger->IsEnabled()) {
      continue;
    }
    const auto observed_channels = trigger->GetObservedChannels();
    channels.insert(observed_channels.begin(), observed_channels.end());
  }
  return channels;
}

void RoadlogTriggerManager::SetDropBackgroundTriggers(
    const bool drop_background_triggers) {
  std::lock_guard<std::mutex> lock(event_mutex_);
  drop_background_triggers_ = drop_background_triggers;
}

void RoadlogTriggerManager::PurgePendingBackgroundTriggers() {
  std::lock_guard<std::mutex> lock(event_mutex_);
  size_t purged = 0;
  pending_trigger_events_.erase(
      std::remove_if(pending_trigger_events_.begin(),
                     pending_trigger_events_.end(),
                     [&purged](const TriggerEvent& event) {
                       if (event.priority == TriggerPriority::kP2Background) {
                         ++purged;
                         return true;
                       }
                       return false;
                     }),
      pending_trigger_events_.end());
  background_drop_count_.fetch_add(purged);
}

uint64_t RoadlogTriggerManager::GetDroppedTriggerCount() const {
  return guarded_drop_count_.load() + background_drop_count_.load();
}

void RoadlogTriggerManager::LoadChannelFrequencyGuard(
    const SmartRecordTrigger& trigger_conf) {
  if (!trigger_conf.has_runtime_protection() ||
      !trigger_conf.runtime_protection().has_channel_frequency_guard()) {
    return;
  }
  const auto& guard = trigger_conf.runtime_protection().channel_frequency_guard();
  if (guard.min_interval_ms() > 0.0) {
    anomaly_min_interval_ns_ =
        static_cast<uint64_t>(guard.min_interval_ms() * 1000000.0);
  }
  if (guard.lock_duration_sec() > 0) {
    anomaly_lock_duration_ns_ = static_cast<uint64_t>(guard.lock_duration_sec()) *
                                1000000000ULL;
  }
  if (guard.safety_max_rate_hz() > 0.0) {
    safety_min_interval_ns_ =
        static_cast<uint64_t>(1000000000.0 / guard.safety_max_rate_hz());
  }
}

bool RoadlogTriggerManager::ShouldDropMessageForChannel(
    const std::string& channel_name, const uint64_t now) {
  auto& state = channel_guard_state_[channel_name];
  if (state.last_received_time != 0 &&
      now - state.last_received_time < anomaly_min_interval_ns_) {
    state.lock_until_time =
        std::max(state.lock_until_time, now + anomaly_lock_duration_ns_);
    if (now - state.last_warn_time > 1000000000ULL) {
      state.last_warn_time = now;
      AWARN << "ERR_CHANNEL_FREQUENCY_OVERFLOW: " << channel_name
            << " interval_ns=" << (now - state.last_received_time)
            << " safety_min_interval_ns=" << safety_min_interval_ns_;
    }
  }
  state.last_received_time = now;
  const uint64_t required_interval =
      now < state.lock_until_time ? safety_min_interval_ns_ : 0;
  if (required_interval == 0) {
    return false;
  }
  if (state.last_forwarded_time != 0 &&
      now - state.last_forwarded_time < required_interval) {
    guarded_drop_count_.fetch_add(1);
    return true;
  }
  state.last_forwarded_time = now;
  return false;
}

void RoadlogTriggerManager::HandleTriggerMessage(
    const std::string& channel_name,
    const std::shared_ptr<RawMessage>& message) {
  if (message == nullptr) {
    AERROR << "trigger message is nullptr, channel: " << channel_name;
    return;
  }
  RecordMessage record_message;
  record_message.channel_name = channel_name;
  record_message.content = message->message;
  record_message.time = Time::Now().ToNanosecond();
  std::lock_guard<std::mutex> lock(trigger_mutex_);
  if (ShouldDropMessageForChannel(channel_name, record_message.time)) {
    return;
  }
  const auto trigger_iter = channel_triggers_.find(channel_name);
  if (trigger_iter == channel_triggers_.end()) {
    return;
  }
  for (auto* trigger : trigger_iter->second) {
    trigger->Pull(record_message);
  }
}

void RoadlogTriggerManager::HandleTriggerEvent(
    const TriggerEvent& trigger_event) {
  std::lock_guard<std::mutex> lock(event_mutex_);
  if (drop_background_triggers_ &&
      trigger_event.priority == TriggerPriority::kP2Background) {
    background_drop_count_.fetch_add(1);
    return;
  }
  pending_trigger_events_.push_back(trigger_event);
}

}  // namespace data
}  // namespace apollo

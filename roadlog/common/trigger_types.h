#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>

namespace apollo {
namespace data {

enum class TriggerGroup {
  kIncident = 0,
  kPeriodicSnapshot = 1,
};

enum class TriggerPriority {
  kP0Critical = 0,
  kP1Important = 1,
  kP2Background = 2,
};

struct TriggerEvent {
  std::string trigger_name;
  std::string description;
  TriggerGroup group = TriggerGroup::kIncident;
  TriggerPriority priority = TriggerPriority::kP1Important;
  uint64_t trigger_time = 0;
  uint64_t backward_time = 0;
  uint64_t forward_time = 0;
  uint64_t cooldown_time = 0;
  uint64_t begin_time = 0;
  uint64_t end_time = 0;
};

struct TriggerSummary {
  std::string trigger_name;
  std::string description;
  TriggerGroup group = TriggerGroup::kIncident;
  TriggerPriority priority = TriggerPriority::kP1Important;
  uint64_t first_trigger_time = 0;
  uint64_t last_trigger_time = 0;
  uint64_t backward_time = 0;
  uint64_t forward_time = 0;
  uint64_t cooldown_time = 0;
  size_t count = 0;
};

struct ArbitratedEvent {
  uint64_t event_id = 0;
  TriggerGroup group = TriggerGroup::kIncident;
  TriggerPriority highest_priority = TriggerPriority::kP2Background;
  uint64_t first_trigger_time = 0;
  uint64_t last_trigger_time = 0;
  uint64_t window_begin_time = 0;
  uint64_t window_end_time = 0;
  uint64_t export_ready_time = 0;
  size_t total_trigger_count = 0;
  size_t suppressed_duplicate_count = 0;
  bool exported = false;
  std::map<std::string, TriggerSummary> trigger_summaries;
};

}  // namespace data
}  // namespace apollo

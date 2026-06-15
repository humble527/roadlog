#pragma once

#include <cstdint>
#include <vector>

#include "roadlog/common/trigger_types.h"

namespace apollo {
namespace data {

class TriggerArbiter {
 public:
  TriggerArbiter() = default;

  ArbitratedEvent RegisterTrigger(const TriggerEvent& trigger_event);
  std::vector<ArbitratedEvent> GetExportCandidates(uint64_t current_time,
                                                   bool include_all) const;
  void MarkExported(uint64_t event_id);
  void RemoveEvent(uint64_t event_id);

 private:
  ArbitratedEvent* FindMergeCandidate(const TriggerEvent& trigger_event);
  ArbitratedEvent CreateEvent(const TriggerEvent& trigger_event);
  void MergeTrigger(const TriggerEvent& trigger_event, ArbitratedEvent* event);
  void UpdateTriggerSummary(const TriggerEvent& trigger_event,
                            ArbitratedEvent* event);

  uint64_t next_event_id_ = 1;
  std::vector<ArbitratedEvent> events_;
};

}  // namespace data
}  // namespace apollo

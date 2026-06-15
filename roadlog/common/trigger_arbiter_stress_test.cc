#include "roadlog/common/trigger_arbiter.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>

#include "gtest/gtest.h"

namespace apollo {
namespace data {
namespace {

constexpr uint64_t kNsPerSecond = 1000000000ULL;

size_t ReadCurrentRssKb() {
  std::ifstream status("/proc/self/status");
  std::string key;
  size_t value = 0;
  std::string unit;
  while (status >> key >> value >> unit) {
    if (key == "VmRSS:") {
      return value;
    }
  }
  return 0;
}

TriggerEvent MakeIncidentTrigger(const uint64_t index) {
  TriggerEvent event;
  event.trigger_name = "HardBrakeTrigger";
  event.description = "hard brake";
  event.group = TriggerGroup::kIncident;
  event.trigger_time = index * 10000000ULL;
  event.backward_time = 5 * kNsPerSecond;
  event.forward_time = 2 * kNsPerSecond;
  event.cooldown_time = 1 * kNsPerSecond;
  event.begin_time = event.trigger_time - event.backward_time;
  event.end_time = event.trigger_time + event.forward_time;
  return event;
}

TEST(TriggerArbiterStressTest, HandlesLargeTriggerStreamWithinResourceBudget) {
  TriggerArbiter arbiter;

  constexpr uint64_t kTriggerCount = 200000;
  const size_t rss_before_kb = ReadCurrentRssKb();
  const auto begin = std::chrono::steady_clock::now();
  for (uint64_t i = 1; i <= kTriggerCount; ++i) {
    (void)arbiter.RegisterTrigger(MakeIncidentTrigger(i));
  }
  const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                              std::chrono::steady_clock::now() - begin)
                              .count();
  const size_t rss_after_kb = ReadCurrentRssKb();

  const auto events = arbiter.GetExportCandidates(UINT64_MAX, true);
  EXPECT_FALSE(events.empty());
  EXPECT_LT(elapsed_ms, 8000);
  EXPECT_LT(rss_after_kb >= rss_before_kb ? (rss_after_kb - rss_before_kb) : 0,
            180 * 1024);
}

}  // namespace
}  // namespace data
}  // namespace apollo

#include "roadlog/processor/roadlog_lifecycle_coordinator.h"

#include <chrono>

#include "gtest/gtest.h"

namespace apollo {
namespace data {
namespace {

using namespace std::chrono_literals;

TEST(RoadlogLifecycleCoordinatorTest, TerminatesOnRequest) {
  RoadlogLifecycleCoordinator coordinator(100ms, 200ms);
  coordinator.Start();
  EXPECT_FALSE(coordinator.IsTerminating());

  coordinator.RequestTerminate();
  EXPECT_TRUE(coordinator.IsTerminating());
}

TEST(RoadlogLifecycleCoordinatorTest, TicksAtConfiguredPeriods) {
  RoadlogLifecycleCoordinator coordinator(100ms, 150ms);
  coordinator.Start();

  const auto base = std::chrono::steady_clock::now();

  EXPECT_FALSE(coordinator.ShouldTickPassiveTriggers(base));
  EXPECT_FALSE(coordinator.ShouldPublishRecordingStatus(base));

  const auto passive_due = base + 101ms;
  EXPECT_TRUE(coordinator.ShouldTickPassiveTriggers(passive_due));
  EXPECT_FALSE(coordinator.ShouldTickPassiveTriggers(passive_due));

  const auto status_due = base + 151ms;
  EXPECT_TRUE(coordinator.ShouldPublishRecordingStatus(status_due));
  EXPECT_FALSE(coordinator.ShouldPublishRecordingStatus(status_due));
}

TEST(RoadlogLifecycleCoordinatorTest, SupportsDynamicPassivePeriodUpdates) {
  RoadlogLifecycleCoordinator coordinator(200ms, 1s);
  coordinator.Start();

  const auto base = std::chrono::steady_clock::now();
  coordinator.SetPassiveTriggerPeriod(50ms);
  EXPECT_TRUE(coordinator.ShouldTickPassiveTriggers(base + 60ms));
}

}  // namespace
}  // namespace data
}  // namespace apollo

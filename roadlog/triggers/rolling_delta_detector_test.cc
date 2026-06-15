#include "roadlog/triggers/rolling_delta_detector.h"

#include "gtest/gtest.h"

namespace apollo {
namespace data {
namespace {

TEST(RollingDeltaDetectorTest, DoesNotTriggerWithoutEnoughSamples) {
  RollingDeltaDetector detector(3, 2.0f, 50.0f);
  detector.Enqueue(10.0f);
  detector.Enqueue(10.0f);
  detector.Enqueue(10.0f);
  EXPECT_FALSE(detector.IsTriggered());
}

TEST(RollingDeltaDetectorTest, TriggersWhenDeltaExceedsThreshold) {
  RollingDeltaDetector detector(3, 2.0f, 50.0f);
  detector.Enqueue(10.0f);
  detector.Enqueue(10.0f);
  detector.Enqueue(10.0f);
  detector.Enqueue(5.0f);
  detector.Enqueue(5.0f);
  detector.Enqueue(5.0f);
  EXPECT_TRUE(detector.IsTriggered());
}

TEST(RollingDeltaDetectorTest, FlagsNoisyValuesByBoundsAndJitter) {
  RollingDeltaDetector bounded_detector(3, 2.0f, 20.0f, true, -100.0f, 100.0f);
  EXPECT_TRUE(bounded_detector.IsNoisy(101.0f));

  RollingDeltaDetector jitter_detector(3, 2.0f, 20.0f);
  jitter_detector.Enqueue(0.0f);
  EXPECT_TRUE(jitter_detector.IsNoisy(25.0f));
  EXPECT_FALSE(jitter_detector.IsNoisy(10.0f));
}

}  // namespace
}  // namespace data
}  // namespace apollo

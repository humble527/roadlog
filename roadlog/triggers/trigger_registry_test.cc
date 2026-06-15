#include "roadlog/triggers/trigger_registry.h"

#include <set>
#include <string>

#include "gtest/gtest.h"
#include "roadlog/triggers/trigger_base.h"

namespace apollo {
namespace data {
namespace {

TEST(TriggerRegistryTest, CreatesFullDefaultTriggerSet) {
  auto triggers = CreateDefaultTriggers();
  ASSERT_EQ(5U, triggers.size());

  std::set<std::string> names;
  for (const auto& trigger : triggers) {
    ASSERT_NE(trigger, nullptr);
    names.insert(trigger->GetTriggerName());
  }

  const std::set<std::string> expected = {
      "DriveEventTrigger", "EmergencyModeTrigger", "HardBrakeTrigger",
      "RegularIntervalTrigger", "SwerveTrigger"};
  EXPECT_EQ(expected, names);
}

}  // namespace
}  // namespace data
}  // namespace apollo

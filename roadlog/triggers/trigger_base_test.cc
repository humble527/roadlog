#include "roadlog/triggers/trigger_base.h"

#include "gtest/gtest.h"

namespace apollo {
namespace data {
namespace {

class FakeTrigger : public TriggerBase {
 public:
  FakeTrigger() { trigger_name_ = "FakeTrigger"; }

  void Pull(const cyber::record::RecordMessage& msg) override {
    last_msg_time_ = msg.time;
  }

  uint64_t last_msg_time() const { return last_msg_time_; }
  void Fire(const uint64_t msg_time) { TriggerIt(msg_time); }

 private:
  uint64_t last_msg_time_ = 0;
};

TEST(TriggerBaseTest, MissingTriggerConfigDefaultsToDisabled) {
  SmartRecordTrigger trigger_conf;
  FakeTrigger trigger;

  EXPECT_TRUE(trigger.Init(trigger_conf, [](const TriggerEvent&) {}));
  EXPECT_FALSE(trigger.IsEnabled());
}

TEST(TriggerBaseTest, MapsPriorityFromConfig) {
  SmartRecordTrigger trigger_conf;
  auto* trigger = trigger_conf.add_triggers();
  trigger->set_trigger_name("FakeTrigger");
  trigger->set_enabled(true);
  trigger->set_priority(Trigger::P0_CRITICAL);

  FakeTrigger fake_trigger;
  TriggerEvent event;
  ASSERT_TRUE(fake_trigger.Init(
      trigger_conf, [&event](const TriggerEvent& trigger_event) {
        event = trigger_event;
      }));
  fake_trigger.Fire(1234);
  EXPECT_EQ(TriggerPriority::kP0Critical, event.priority);
}

TEST(TriggerBaseTest, DetectsBackgroundTriggers) {
  SmartRecordTrigger trigger_conf;
  auto* trigger = trigger_conf.add_triggers();
  trigger->set_trigger_name("FakeTrigger");
  trigger->set_enabled(true);
  trigger->set_priority(Trigger::P2_BACKGROUND);

  FakeTrigger fake_trigger;
  EXPECT_TRUE(fake_trigger.Init(trigger_conf, [](const TriggerEvent&) {}));
  EXPECT_TRUE(fake_trigger.IsBackgroundTrigger());
}

}  // namespace
}  // namespace data
}  // namespace apollo

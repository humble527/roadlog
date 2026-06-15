#include "roadlog/processor/roadlog_export_scheduler.h"

#include <cstdint>

#include "gtest/gtest.h"

#include "roadlog/common/roadlog_layout.h"
#include "roadlog/processor/roadlog_event_exporter.h"
#include "roadlog/processor/roadlog_event_manager.h"
#include "roadlog/processor/roadlog_segment_manager.h"
#include "roadlog/processor/roadlog_trigger_manager.h"

namespace apollo {
namespace data {
namespace {

TEST(RoadlogExportSchedulerTest, RejectsNullDependencies) {
  RoadlogExportScheduler scheduler(nullptr, nullptr, nullptr, nullptr);
  EXPECT_FALSE(scheduler.Sync(0, false, "/tmp/roadlog_scheduler_test/events"));
}

TEST(RoadlogExportSchedulerTest, SyncSucceedsWhenNoEventPending) {
  const auto layout = BuildRoadlogLayout("/tmp/roadlog_export_scheduler_test");
  RoadlogTriggerManager trigger_manager;
  RoadlogSegmentManager segment_manager(layout);
  RoadlogEventManager event_manager;
  RoadlogEventExporter exporter;
  RoadlogExportScheduler scheduler(&trigger_manager, &segment_manager,
                                   &event_manager, &exporter);

  EXPECT_TRUE(scheduler.Sync(1234, false, layout.events_dir));
}

}  // namespace
}  // namespace data
}  // namespace apollo

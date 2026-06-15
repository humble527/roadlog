#include "roadlog/common/roadlog_layout.h"

#include "gtest/gtest.h"

namespace apollo {
namespace data {
namespace {

TEST(RoadlogLayoutTest, BuildsDerivedDirectoriesFromRoot) {
  const auto layout = BuildRoadlogLayout("/tmp/roadlog/task-001");

  EXPECT_EQ("/tmp/roadlog/task-001", layout.root_dir);
  EXPECT_EQ("/tmp/roadlog/task-001/ring", layout.ring_dir);
  EXPECT_EQ("/tmp/roadlog/task-001/events", layout.events_dir);
  EXPECT_EQ("/tmp/roadlog/task-001/meta", layout.meta_dir);
  EXPECT_EQ("/tmp/roadlog/task-001/ring/roadlog.record", layout.ring_file_prefix);
  EXPECT_EQ("/tmp/roadlog/task-001/meta/trigger_events.log",
            layout.trigger_log_path);
}

}  // namespace
}  // namespace data
}  // namespace apollo

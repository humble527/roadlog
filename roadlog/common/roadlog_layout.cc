#include "roadlog/common/roadlog_layout.h"

#include "absl/strings/str_cat.h"

namespace apollo {
namespace data {

RoadlogLayout BuildRoadlogLayout(const std::string& root_dir) {
  RoadlogLayout layout;
  layout.root_dir = root_dir;
  layout.ring_dir = absl::StrCat(root_dir, "/ring");
  layout.events_dir = absl::StrCat(root_dir, "/events");
  layout.meta_dir = absl::StrCat(root_dir, "/meta");
  layout.ring_file_prefix = absl::StrCat(layout.ring_dir, "/roadlog.record");
  layout.trigger_log_path = absl::StrCat(layout.meta_dir, "/trigger_events.log");
  return layout;
}

}  // namespace data
}  // namespace apollo

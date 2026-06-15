#pragma once

#include <string>

namespace apollo {
namespace data {

struct RoadlogLayout {
  std::string root_dir;
  std::string ring_dir;
  std::string events_dir;
  std::string meta_dir;
  std::string ring_file_prefix;
  std::string trigger_log_path;
};

RoadlogLayout BuildRoadlogLayout(const std::string& root_dir);

}  // namespace data
}  // namespace apollo

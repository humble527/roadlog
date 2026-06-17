/******************************************************************************
 * Copyright 2026 The Apollo Authors. All Rights Reserved.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *****************************************************************************/

#pragma once

#include <cstddef>
#include <fstream>
#include <string>

namespace apollo {
namespace data {

class RoadlogSequentialWriter {
 public:
  bool Open(const std::string& path);
  bool Append(const std::string& data);
  bool Flush();
  void Close();

  bool is_open() const { return output_.is_open(); }

 private:
  static constexpr std::size_t kBlockSizeBytes = 4U * 1024U * 1024U;

  bool FlushBuffer();

  std::string path_;
  std::ofstream output_;
  std::string buffer_;
};

}  // namespace data
}  // namespace apollo

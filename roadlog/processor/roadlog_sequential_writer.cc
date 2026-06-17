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

#include "roadlog/processor/roadlog_sequential_writer.h"

#include <algorithm>

#include "cyber/common/log.h"

namespace apollo {
namespace data {

bool RoadlogSequentialWriter::Open(const std::string& path) {
  path_ = path;
  output_.open(path_, std::ios::out | std::ios::trunc | std::ios::binary);
  if (!output_) {
    AERROR << "failed to open sequential writer: " << path_;
    return false;
  }
  buffer_.clear();
  buffer_.reserve(kBlockSizeBytes);
  return true;
}

bool RoadlogSequentialWriter::Append(const std::string& data) {
  if (!output_.is_open()) {
    return false;
  }
  buffer_.append(data);
  if (buffer_.size() >= kBlockSizeBytes) {
    return FlushBuffer();
  }
  return true;
}

bool RoadlogSequentialWriter::Flush() {
  if (!output_.is_open()) {
    return false;
  }
  return FlushBuffer();
}

void RoadlogSequentialWriter::Close() {
  if (output_.is_open()) {
    FlushBuffer();
    output_.close();
  }
  buffer_.clear();
}

bool RoadlogSequentialWriter::FlushBuffer() {
  if (buffer_.empty()) {
    output_.flush();
    return static_cast<bool>(output_);
  }
  output_.write(buffer_.data(), static_cast<std::streamsize>(buffer_.size()));
  output_.flush();
  if (!output_) {
    return false;
  }
  buffer_.clear();
  return true;
}

}  // namespace data
}  // namespace apollo

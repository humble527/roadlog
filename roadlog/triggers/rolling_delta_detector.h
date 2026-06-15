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

#include <cmath>
#include <cstddef>
#include <deque>

namespace apollo {
namespace data {

class RollingDeltaDetector {
 public:
  RollingDeltaDetector(size_t queue_size, float max_delta, float noisy_diff,
                       bool enforce_bounds = false, float min_bound = 0.0f,
                       float max_bound = 0.0f)
      : queue_size_(queue_size),
        max_delta_(max_delta),
        noisy_diff_(noisy_diff),
        enforce_bounds_(enforce_bounds),
        min_bound_(min_bound),
        max_bound_(max_bound) {}

  bool IsNoisy(float value) const {
    if (enforce_bounds_ && (value < min_bound_ || value > max_bound_)) {
      return true;
    }
    const float previous =
        current_queue_.empty() ? 0.0f : current_queue_.back();
    return std::fabs(previous - value) > noisy_diff_;
  }

  void Enqueue(float value) {
    current_queue_.emplace_back(value);
    current_total_ += value;
    if (current_queue_.size() > queue_size_) {
      const float current_front = current_queue_.front();
      current_queue_.pop_front();
      current_total_ -= current_front;

      history_queue_.emplace_back(current_front);
      history_total_ += current_front;
      if (history_queue_.size() > queue_size_) {
        history_total_ -= history_queue_.front();
        history_queue_.pop_front();
      }
    }
  }

  bool IsTriggered() const {
    if (current_queue_.size() < queue_size_ ||
        history_queue_.size() < queue_size_) {
      return false;
    }
    const float delta =
        (history_total_ - current_total_) / static_cast<float>(queue_size_);
    return delta > max_delta_;
  }

 private:
  size_t queue_size_ = 0;
  float max_delta_ = 0.0f;
  float noisy_diff_ = 0.0f;
  bool enforce_bounds_ = false;
  float min_bound_ = 0.0f;
  float max_bound_ = 0.0f;
  std::deque<float> history_queue_;
  std::deque<float> current_queue_;
  float history_total_ = 0.0f;
  float current_total_ = 0.0f;
};

}  // namespace data
}  // namespace apollo

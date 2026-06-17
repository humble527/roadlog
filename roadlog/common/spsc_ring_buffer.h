#pragma once

#include <array>
#include <atomic>
#include <cstddef>

namespace apollo {
namespace data {

template <typename T, std::size_t kCapacity>
class SpscRingBuffer {
 public:
  static_assert(kCapacity > 0, "SpscRingBuffer capacity must be positive");

  bool Push(const T& value) {
    const auto head = head_.load(std::memory_order_relaxed);
    const auto next_head = Increment(head);
    if (next_head == tail_.load(std::memory_order_acquire)) {
      return false;
    }
    buffer_[head] = value;
    head_.store(next_head, std::memory_order_release);
    return true;
  }

  bool Pop(T* value) {
    if (value == nullptr) {
      return false;
    }
    const auto tail = tail_.load(std::memory_order_relaxed);
    if (tail == head_.load(std::memory_order_acquire)) {
      return false;
    }
    *value = buffer_[tail];
    tail_.store(Increment(tail), std::memory_order_release);
    return true;
  }

  bool Empty() const {
    return head_.load(std::memory_order_acquire) ==
           tail_.load(std::memory_order_acquire);
  }

  std::size_t Size() const {
    const auto head = head_.load(std::memory_order_acquire);
    const auto tail = tail_.load(std::memory_order_acquire);
    return head >= tail ? head - tail : kCapacity - (tail - head);
  }

  std::size_t Capacity() const { return kCapacity - 1; }

 private:
  static std::size_t Increment(const std::size_t index) {
    return (index + 1) % kCapacity;
  }

  std::array<T, kCapacity> buffer_{};
  std::atomic<std::size_t> head_{0};
  std::atomic<std::size_t> tail_{0};
};

}  // namespace data
}  // namespace apollo

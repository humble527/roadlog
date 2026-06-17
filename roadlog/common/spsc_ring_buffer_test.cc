#include "roadlog/common/spsc_ring_buffer.h"

#include "gtest/gtest.h"

namespace apollo {
namespace data {
namespace {

TEST(SpscRingBufferTest, PreservesOrderAndCapacity) {
  SpscRingBuffer<int, 4> buffer;
  EXPECT_TRUE(buffer.Push(1));
  EXPECT_TRUE(buffer.Push(2));
  EXPECT_TRUE(buffer.Push(3));
  EXPECT_FALSE(buffer.Push(4));

  int value = 0;
  EXPECT_TRUE(buffer.Pop(&value));
  EXPECT_EQ(1, value);
  EXPECT_TRUE(buffer.Pop(&value));
  EXPECT_EQ(2, value);
  EXPECT_TRUE(buffer.Pop(&value));
  EXPECT_EQ(3, value);
  EXPECT_FALSE(buffer.Pop(&value));
}

}  // namespace
}  // namespace data
}  // namespace apollo

#include "roadlog/processor/roadlog_runtime_metrics.h"

#include <cstdio>

#include "gtest/gtest.h"

namespace apollo {
namespace data {
namespace {

TEST(RoadlogRuntimeMetricsTest, WritesBaselineCsv) {
  const std::string path = "/tmp/roadlog_runtime_metrics_test.csv";
  RoadlogRuntimeMetrics metrics(path);
  ASSERT_TRUE(metrics.Start());
  EXPECT_TRUE(metrics.RecordSample({123, 0.5, 0.4, 10, 1000, 1}));
  EXPECT_TRUE(metrics.RecordSample({456, 0.7, 0.6, 20, 2000, 2}));
  metrics.Stop();

  std::FILE* file = std::fopen(path.c_str(), "r");
  ASSERT_NE(file, nullptr);
  std::fclose(file);
  std::remove(path.c_str());

  const auto summary = metrics.GetSummary();
  EXPECT_EQ(2U, summary.sample_count);
  EXPECT_GE(summary.peak_cpu_ratio, 0.7);
  EXPECT_GE(summary.peak_storage_ratio, 0.6);
}

}  // namespace
}  // namespace data
}  // namespace apollo

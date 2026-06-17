#include "roadlog/processor/roadlog_release_gate.h"

#include "gtest/gtest.h"

namespace apollo {
namespace data {
namespace {

TEST(RoadlogReleaseGateTest, RejectsInvalidProtectionConfig) {
  SmartRecordTrigger trigger_conf;
  auto* policy = trigger_conf.mutable_runtime_protection();
  policy->set_storage_pause_p2_ratio(0.7);
  policy->set_storage_resume_p2_ratio(0.8);
  std::string error;
  EXPECT_FALSE(RoadlogReleaseGate::ValidateConfig(trigger_conf, &error));
  EXPECT_FALSE(error.empty());
}

TEST(RoadlogReleaseGateTest, RejectsOutOfRangeRatios) {
  SmartRecordTrigger trigger_conf;
  auto* policy = trigger_conf.mutable_runtime_protection();
  policy->set_storage_pause_p2_ratio(1.2);
  policy->set_storage_resume_p2_ratio(0.8);
  policy->set_cpu_overload_ratio(0.95);
  policy->set_cpu_recover_ratio(0.8);
  std::string error;
  EXPECT_FALSE(RoadlogReleaseGate::ValidateConfig(trigger_conf, &error));
  EXPECT_FALSE(error.empty());
}

TEST(RoadlogReleaseGateTest, RejectsOverBudgetMetrics) {
  SmartRecordTrigger trigger_conf;
  auto* policy = trigger_conf.mutable_runtime_protection();
  policy->set_storage_pause_p2_ratio(0.9);
  policy->set_storage_resume_p2_ratio(0.8);
  policy->set_cpu_overload_ratio(0.95);
  RoadlogRuntimeMetricsSummary summary;
  summary.peak_cpu_ratio = 0.99;
  summary.peak_storage_ratio = 0.5;
  summary.peak_sync_latency_ns = 1000;
  std::string error;
  EXPECT_FALSE(RoadlogReleaseGate::ValidateMetrics(summary, trigger_conf, &error));
  EXPECT_FALSE(error.empty());
}

}  // namespace
}  // namespace data
}  // namespace apollo

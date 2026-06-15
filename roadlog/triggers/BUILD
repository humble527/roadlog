load("@rules_cc//cc:defs.bzl", "cc_library", "cc_test")

package(default_visibility = ["//visibility:public"])

cc_library(
    name = "rolling_delta_detector",
    hdrs = ["rolling_delta_detector.h"],
)

cc_library(
    name = "drive_event_trigger",
    srcs = ["drive_event_trigger.cc"],
    hdrs = ["drive_event_trigger.h"],
    deps = [
        ":trigger_base",
        "//roadlog:topic_gflags",
    ],
)

cc_library(
    name = "emergency_mode_trigger",
    srcs = ["emergency_mode_trigger.cc"],
    hdrs = ["emergency_mode_trigger.h"],
    deps = [
        ":trigger_base",
        "//roadlog:topic_gflags",
        "@wheelos_common_msgs//common_msgs/chassis_msgs:chassis_cc_proto",
    ],
)

cc_library(
    name = "hard_brake_trigger",
    srcs = ["hard_brake_trigger.cc"],
    hdrs = ["hard_brake_trigger.h"],
    deps = [
        ":rolling_delta_detector",
        ":trigger_base",
        "//roadlog:topic_gflags",
        "@wheelos_common_msgs//common_msgs/chassis_msgs:chassis_cc_proto",
    ],
)

cc_library(
    name = "swerve_trigger",
    srcs = ["swerve_trigger.cc"],
    hdrs = ["swerve_trigger.h"],
    deps = [
        ":rolling_delta_detector",
        ":trigger_base",
        "//roadlog:topic_gflags",
        "@wheelos_common_msgs//common_msgs/chassis_msgs:chassis_cc_proto",
    ],
)

cc_library(
    name = "regular_interval_trigger",
    srcs = ["regular_interval_trigger.cc"],
    hdrs = ["regular_interval_trigger.h"],
    deps = [
        ":trigger_base",
    ],
)

cc_library(
    name = "trigger_base",
    srcs = ["trigger_base.cc"],
    hdrs = ["trigger_base.h"],
    deps = [
        "@wheelos_core//cyber/common:log",
        "@wheelos_core//cyber/record:record_message",
        "//roadlog/common:trigger_types",
        "//roadlog/proto:smart_recorder_triggers_cc_proto",
    ],
)

cc_library(
    name = "trigger_registry",
    srcs = ["trigger_registry.cc"],
    hdrs = ["trigger_registry.h"],
    deps = [
        ":drive_event_trigger",
        ":emergency_mode_trigger",
        ":hard_brake_trigger",
        ":regular_interval_trigger",
        ":swerve_trigger",
    ],
)

cc_test(
    name = "rolling_delta_detector_test",
    size = "small",
    srcs = ["rolling_delta_detector_test.cc"],
    deps = [
        ":rolling_delta_detector",
        "@com_google_googletest//:gtest_main",
    ],
)

cc_test(
    name = "trigger_registry_test",
    size = "small",
    srcs = ["trigger_registry_test.cc"],
    deps = [
        ":trigger_base",
        ":trigger_registry",
        "@com_google_googletest//:gtest_main",
    ],
)

cc_test(
    name = "trigger_base_test",
    size = "small",
    srcs = ["trigger_base_test.cc"],
    deps = [
        ":trigger_base",
        "@com_google_googletest//:gtest_main",
    ],
)

load("@rules_cc//cc:defs.bzl", "cc_library", "cc_test")

package(default_visibility = ["//visibility:public"])

cc_library(
    name = "roadlog_recording_service",
    srcs = ["roadlog_recording_service.cc"],
    hdrs = ["roadlog_recording_service.h"],
    deps = [
        "@wheelos_core//cyber/common:log",
        "@wheelos_core//cyber/proto:record_cc_proto",
        "@wheelos_core//cyber/record:header_builder",
        "@wheelos_core//cyber/tools/cyber_recorder:recorder",
        "//roadlog/common:roadlog_layout",
        "//roadlog/proto:smart_recorder_triggers_cc_proto",
    ],
)

cc_test(
    name = "roadlog_recording_service_test",
    size = "small",
    srcs = ["roadlog_recording_service_test.cc"],
    deps = [
        ":roadlog_recording_service",
        "@com_google_googletest//:gtest_main",
    ],
)

cc_library(
    name = "roadlog_lifecycle_coordinator",
    srcs = ["roadlog_lifecycle_coordinator.cc"],
    hdrs = ["roadlog_lifecycle_coordinator.h"],
)

cc_test(
    name = "roadlog_lifecycle_coordinator_test",
    size = "small",
    srcs = ["roadlog_lifecycle_coordinator_test.cc"],
    deps = [
        ":roadlog_lifecycle_coordinator",
        "@com_google_googletest//:gtest_main",
    ],
)

cc_library(
    name = "roadlog_sequential_writer",
    srcs = ["roadlog_sequential_writer.cc"],
    hdrs = ["roadlog_sequential_writer.h"],
    deps = [
        "@wheelos_core//cyber/common:log",
    ],
)

cc_library(
    name = "roadlog_runtime_metrics",
    srcs = ["roadlog_runtime_metrics.cc"],
    hdrs = ["roadlog_runtime_metrics.h"],
    deps = [
        "//roadlog/common:spsc_ring_buffer",
        ":roadlog_sequential_writer",
        "@wheelos_core//cyber/common:log",
        "@com_google_absl//absl/strings",
    ],
)

cc_test(
    name = "roadlog_runtime_metrics_test",
    size = "small",
    srcs = ["roadlog_runtime_metrics_test.cc"],
    deps = [
        ":roadlog_runtime_metrics",
        "@com_google_googletest//:gtest_main",
    ],
)

cc_test(
    name = "roadlog_release_gate_test",
    size = "small",
    srcs = ["roadlog_release_gate_test.cc"],
    deps = [
        ":roadlog_runtime_metrics",
        ":roadlog_release_gate",
        "//roadlog/proto:smart_recorder_triggers_cc_proto",
        "@com_google_googletest//:gtest_main",
    ],
)

cc_library(
    name = "roadlog_release_gate",
    hdrs = ["roadlog_release_gate.h"],
    deps = [
        ":roadlog_runtime_metrics",
        "//roadlog/proto:smart_recorder_triggers_cc_proto",
    ],
)

cc_library(
    name = "roadlog_export_scheduler",
    srcs = ["roadlog_export_scheduler.cc"],
    hdrs = ["roadlog_export_scheduler.h"],
    deps = [
        ":roadlog_event_exporter",
        ":roadlog_event_manager",
        ":roadlog_segment_manager",
        ":roadlog_trigger_manager",
        "@wheelos_core//cyber/common:log",
    ],
)

cc_test(
    name = "roadlog_export_scheduler_test",
    size = "small",
    srcs = ["roadlog_export_scheduler_test.cc"],
    deps = [
        ":roadlog_event_exporter",
        ":roadlog_event_manager",
        ":roadlog_export_scheduler",
        ":roadlog_segment_manager",
        ":roadlog_trigger_manager",
        "//roadlog/common:roadlog_layout",
        "@com_google_googletest//:gtest_main",
    ],
)

cc_library(
    name = "roadlog_trigger_manager",
    srcs = ["roadlog_trigger_manager.cc"],
    hdrs = ["roadlog_trigger_manager.h"],
    deps = [
        "@wheelos_core//cyber",
        "//roadlog/proto:smart_recorder_triggers_cc_proto",
        "//roadlog/triggers:trigger_registry",
    ],
)

cc_library(
    name = "roadlog_segment_manager",
    srcs = ["roadlog_segment_manager.cc"],
    hdrs = [
        "roadlog_runtime_types.h",
        "roadlog_segment_manager.h",
    ],
    deps = [
        "@wheelos_core//cyber/common:file",
        "@wheelos_core//cyber/common:log",
        "@wheelos_core//cyber/record:record_file_reader",
        "//roadlog/common:roadlog_layout",
        "//roadlog/common:trigger_arbiter",
        "@com_google_absl//absl/strings",
    ],
)

cc_library(
    name = "roadlog_event_manager",
    srcs = ["roadlog_event_manager.cc"],
    hdrs = ["roadlog_event_manager.h"],
    deps = [
        ":roadlog_segment_manager",
        "//roadlog/common:trigger_arbiter",
        "@com_google_absl//absl/strings",
    ],
)

cc_library(
    name = "roadlog_event_exporter",
    srcs = ["roadlog_event_exporter.cc"],
    hdrs = ["roadlog_event_exporter.h"],
    deps = [
        ":roadlog_segment_manager",
        "@wheelos_core//cyber/common:file",
        "@wheelos_core//cyber/common:log",
        "@wheelos_core//cyber/time",
        "@com_google_absl//absl/strings",
    ],
)

cc_library(
    name = "roadlog_runtime",
    srcs = ["roadlog_runtime.cc"],
    hdrs = ["roadlog_runtime.h"],
    deps = [
        ":roadlog_event_exporter",
        ":roadlog_export_scheduler",
        ":roadlog_event_manager",
        ":roadlog_lifecycle_coordinator",
        ":roadlog_recording_service",
        ":roadlog_segment_manager",
        ":roadlog_runtime_metrics",
        ":roadlog_trigger_manager",
        ":roadlog_release_gate",
        "//roadlog:topic_gflags",
        "@wheelos_core//cyber",
        "@wheelos_core//cyber/common:file",
        "@wheelos_core//cyber/common:log",
        "@wheelos_core//cyber:init",
        "//roadlog/proto:smart_recorder_status_cc_proto",
        "//roadlog/common:roadlog_layout",
        "@com_google_absl//absl/strings",
    ],
)

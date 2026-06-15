load("@rules_cc//cc:defs.bzl", "cc_binary", "cc_library")

package(default_visibility = ["//visibility:public"])

cc_binary(
    name = "smart_recorder",
    srcs = ["smart_recorder.cc"],
    deps = [
        ":smart_recorder_gflags",
        ":topic_gflags",
        "//roadlog/processor:roadlog_runtime",
    ],
)

cc_library(
    name = "smart_recorder_gflags",
    srcs = ["smart_recorder_gflags.cc"],
    hdrs = ["smart_recorder_gflags.h"],
    deps = [
        "@com_github_gflags_gflags//:gflags",
    ],
)

cc_library(
    name = "topic_gflags",
    srcs = ["topic_gflags.cc"],
    hdrs = ["topic_gflags.h"],
    deps = [
        "@com_github_gflags_gflags//:gflags",
    ],
)

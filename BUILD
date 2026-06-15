load("@rules_pkg//pkg:mappings.bzl", "pkg_files")
load("@rules_pkg//pkg:tar.bzl", "pkg_tar")

alias(
    name = "smart_recorder",
    actual = "//roadlog:smart_recorder",
)

pkg_files(
    name = "roadlog_runtime_files",
    srcs = [
        "//roadlog:smart_recorder",
        "//roadlog/conf:smart_recorder_config",
    ],
    prefix = "roadlog",
)

pkg_tar(
    name = "roadlog_runtime_tar",
    srcs = [":roadlog_runtime_files"],
    extension = "tar.gz",
)

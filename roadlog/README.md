# Roadlog (Bzlmod)

`roadlog` is now an independent Bzlmod repository. Other projects can consume it
directly through `bazel_dep` or use a prebuilt runtime package.

## Dependencies

`roadlog` depends on:

- `@core` for Cyber runtime and record processing
- `@wheelos_common_msgs` for chassis/control/drive-event/header protobuf types

## Use as a dependency

Add this to the consumer repository `MODULE.bazel`:

```starlark
bazel_dep(name = "roadlog", version = "0.1.0")
```

Run Roadlog directly from the dependency:

```bash
bazel run @roadlog//roadlog:smart_recorder -- \
  --source_records_dir=/tmp/roadlog/source \
  --restored_output_dir=/tmp/roadlog/output \
  --smart_recorder_config_filename=/path/to/smart_recorder_config.pb.txt
```

## Build distributable runtime package

Build target `//:roadlog_runtime_tar` to generate a distributable archive
including `smart_recorder` and the default config:

```bash
bazel build //:roadlog_runtime_tar
```

## Architecture highlights

Current implementation follows a clear and testable split:

- Runtime orchestration: `RoadlogRuntime`
- Lifecycle control: `RoadlogLifecycleCoordinator`
- Export orchestration: `RoadlogExportScheduler`
- Trigger creation and wiring: `TriggerRegistry` + `RoadlogTriggerManager`
- Shared trigger detection logic: `RollingDeltaDetector`
- Runtime protection loop: CPU/storage-aware `NORMAL/DEGRADED/PROTECT` mode
  with dynamic slice scaling and background-trigger shedding under pressure

## Goals and SLOs

- **Safety**: recording must not preempt perception/planning CPU; use business-core
  isolation and lowest-priority scheduling.
- **Performance**: P0 events should start slice freezing within `<=200ms`, and write
  drop rate should stay below `0.1%`.
- **Stability**: under resource pressure, the runtime should converge to a stable
  degraded state within `30s` without oscillating start/stop behavior.

## Design notes

- `SpscRingBuffer` is only the in-memory cache before disk flush.
- `RoadlogTriggerManager` owns data mining, filtering, and channel anomaly protection.
- `RoadlogEventManager` owns arbitration, dynamic slicing, and export planning.
- `RoadlogRuntime` owns protection transitions, thread isolation, and release gates.
- `RoadlogSequentialWriter` is append-only and must fail closed on I/O errors.

## Tests

Run key unit tests:

```bash
bazel test \
  //roadlog/common:roadlog_layout_test \
  //roadlog/common:trigger_arbiter_test \
  //roadlog/processor:roadlog_recording_service_test \
  //roadlog/processor:roadlog_lifecycle_coordinator_test \
  //roadlog/processor:roadlog_export_scheduler_test \
  //roadlog/triggers:trigger_base_test \
  //roadlog/triggers:rolling_delta_detector_test \
  //roadlog/triggers:trigger_registry_test
```

Run stress test (throughput and resource-budget guard):

```bash
bazel test //roadlog/common:trigger_arbiter_stress_test
```

## Runtime note

The executable still depends on Cyber runtime configuration
`/apollo/cyber/conf/cyber.pb.conf`. If this file is missing in the target
environment, `cyber::Init` will fail during startup.

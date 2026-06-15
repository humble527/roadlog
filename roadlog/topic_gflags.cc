#include "roadlog/topic_gflags.h"

DEFINE_string(chassis_topic, "/apollo/canbus/chassis", "Chassis topic name.");
DEFINE_string(drive_event_topic, "/apollo/drive_event", "Drive event topic name.");
DEFINE_string(recorder_status_topic, "/apollo/monitor/recorder/status",
              "Smart recorder status topic name.");

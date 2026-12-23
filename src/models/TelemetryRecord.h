// models/TelemetryRecord.h
#pragma once
#include "AppConfig.h"

struct TelemetryRecord {
    uint32_t sequence = 0;
    size_t length = 0;
    char json[RECORD_MAX_BYTES] = {};
};
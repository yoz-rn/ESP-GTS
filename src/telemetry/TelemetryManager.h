#pragma once
#include "../models/DeviceConfig.h"
#include "../models/TelemetryRecord.h"

class TelemetryManager {
public:
    using RecordHandler = void (*)(const TelemetryRecord& record, void* ctx);
    bool begin(RecordHandler handler, void* ctx);
    void publish(const DeviceConfig& cfg, const size_t* due, const float* values, size_t count);
private:
    bool reserve();                 // pesan blok sequence di NVS
    uint32_t _next = 1, _limit = 0;
    TelemetryRecord _record;        // buffer dipakai ulang
    RecordHandler _handler = nullptr;
    void* _ctx = nullptr;
};
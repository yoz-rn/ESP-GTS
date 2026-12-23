#include "TelemetryManager.h"
#include <ArduinoJson.h>
#include <nvs.h>
#include <math.h>
#include "../utils/TimeManager.h"

bool TelemetryManager::begin(RecordHandler handler, void* ctx) {
    _handler = handler;
    _ctx = ctx;
    nvs_handle_t h;
    if (nvs_open("telemetry", NVS_READWRITE, &h) != ESP_OK) return false;
    nvs_get_u32(h, "seq", &_next);          // tetap 1 jika belum ada
    nvs_close(h);
    return reserve();
}

bool TelemetryManager::reserve() {
    nvs_handle_t h;
    if (nvs_open("telemetry", NVS_READWRITE, &h) != ESP_OK) return false;
    bool ok = nvs_set_u32(h, "seq", _next + SEQ_BLOCK) == ESP_OK && nvs_commit(h) == ESP_OK;
    nvs_close(h);
    if (ok) _limit = _next + SEQ_BLOCK;
    return ok;
}

void TelemetryManager::publish(const DeviceConfig& cfg, const size_t* due,
                               const float* values, size_t count) {
    for (size_t g = 0; g < cfg.groupCount; g++) {
        JsonDocument doc;
        JsonArray params;
        for (size_t i = 0; i < count; i++) {
            const SensorParameter& p = cfg.sensors[due[i]];
            if (strcmp(p.groupId, cfg.groups[g].id) != 0) continue;
            if (params.isNull()) {                       // header, sekali per record
                if (_next >= _limit && !reserve()) return;
                char msgId[48], ts[24];
                snprintf(msgId, sizeof(msgId), "%s-%06lu", DEVICE_ID, (unsigned long)_next);
                doc["message_id"] = msgId;
                doc["device_id"] = DEVICE_ID;
                doc["island_id"] = ISLAND_ID;
                doc["sequence"] = _next;
                if (isoUtcNow(ts, sizeof(ts))) doc["timestamp"] = ts;
                else doc["timestamp"] = nullptr;
                doc["group"] = cfg.groups[g].id;
                params = doc["parameters"].to<JsonArray>();
            }
            JsonObject o = params.add<JsonObject>();
            o["id"] = p.id;
            o["value"] = round(values[i] * 100.0) / 100.0;
            o["unit"] = p.unit;
            o["quality"] = "good";
        }
        if (params.isNull()) continue;                   // tidak ada yang jatuh tempo

        _record.sequence = _next++;
        if (measureJson(doc) >= sizeof(_record.json)) {
            Serial.println("[Telemetry] record terlalu besar");
            continue;
        }
        _record.length = serializeJson(doc, _record.json, sizeof(_record.json));
        _handler(_record, _ctx);
    }
}
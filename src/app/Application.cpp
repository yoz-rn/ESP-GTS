#include "Application.h"
#include <LittleFS.h>
#include "secrets.h"
#include "../utils/TimeManager.h"

Application::Application() : _network(ssid, password), _api(_network) {}

bool Application::begin() {
    bool fsReady = LittleFS.begin(false);
    if (!fsReady) Serial.println("[App] LittleFS gagal mount");

    if (!_config.begin()) return false;
    if (!fsReady || !_queue.begin()) Serial.println("[App] Queue tidak tersedia");

    if (!_network.beginAP()) return false;
    _network.beginSTA();
    startNtp();
    _api.begin(fsReady);

    auto onRecord = [](const TelemetryRecord& r, void* ctx) {
        auto* self = static_cast<Application*>(ctx);
        bool ok = self->_queue.push(r.json, r.length);
        Serial.printf("[Queue] %s, pending %lu\n", ok ? "tersimpan" : "DITOLAK",
                      (unsigned long)self->_queue.pending());
    };
    if (!_telemetry.begin(onRecord, this)) return false;

    auto onDue = [](const DeviceConfig& cfg, const size_t* due, size_t count, void* ctx) {
        auto* self = static_cast<Application*>(ctx);
        float values[limits::MAX_SENSORS];
        for (size_t i = 0; i < count; i++)
            values[i] = self->_simulator.next(due[i], cfg.sensors[due[i]]);
        self->_telemetry.publish(cfg, due, values, count);
    };
    if (!_scheduler.begin(onDue, this)) return false;
    _scheduler.start();
    if (!_transport.begin()) return false;
    
    return true;
}
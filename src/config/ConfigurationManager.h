#pragma once
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "../models/DeviceConfig.h"

enum class ConfigError : uint8_t {
    None, InvalidId, InvalidText, InvalidRange, InvalidInterval,
    GroupNotFound, Full, NotFound, InUse
};

class ConfigurationManager {
public:
    bool begin();
    ConfigError upsertGroup(const SensorGroup& group);
    ConfigError upsertSensor(const SensorParameter& sensor);
    ConfigError removeGroup(const char* id);
    ConfigError removeSensor(const char* id);
    void snapshot(DeviceConfig& out) const;          // salinan untuk scheduler
    uint32_t revision() const { return _revision; }  // berubah = muat ulang

    bool save();

    private:
    void loadDefaults();
    DeviceConfig _config;
    SemaphoreHandle_t _mutex = nullptr;
    std::atomic<uint32_t> _revision{0};

    bool load();
};
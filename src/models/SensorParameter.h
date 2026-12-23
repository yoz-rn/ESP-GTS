#pragma once
#include "AppConfig.h"

enum class SimMode : uint8_t { Normal, Trending, Anomaly };

struct SensorParameter {
    char id[limits::ID_LEN] = {};
    char name[limits::NAME_LEN] = {};
    char unit[limits::UNIT_LEN] = {};
    char groupId[limits::ID_LEN] = {};
    float minValue = 0, maxValue = 100;
    uint32_t intervalMs = 0;            // 0 = ikut kelompok
    SimMode mode = SimMode::Normal;
    bool enabled = true;
    bool allowOutOfRange = false;       // untuk mode anomaly
};
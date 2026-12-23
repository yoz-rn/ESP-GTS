#pragma once
#include "AppConfig.h"

struct SensorGroup {
    char id[limits::ID_LEN] = {};
    char name[limits::NAME_LEN] = {};
    uint32_t intervalMs = 0;            // 0 = default sistem
    bool enabled = true;
};
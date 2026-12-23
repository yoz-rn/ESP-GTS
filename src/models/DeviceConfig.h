#pragma once
#include <string.h>
#include "SensorParameter.h"
#include "SensorGroup.h"

struct DeviceConfig {
    uint16_t version = 1;
    SensorGroup groups[limits::MAX_GROUPS];
    SensorParameter sensors[limits::MAX_SENSORS];
    size_t groupCount = 0, sensorCount = 0;

    const SensorGroup* findGroup(const char* id) const {
        for (size_t i = 0; i < groupCount; i++)
            if (strcmp(groups[i].id, id) == 0) return &groups[i];
        return nullptr;
    }
    uint32_t intervalFor(const SensorParameter& p) const {
        if (p.intervalMs) return p.intervalMs;
        const SensorGroup* g = findGroup(p.groupId);
        return (g && g->intervalMs) ? g->intervalMs : DEFAULT_INTERVAL_MS;
    }
    bool isActive(const SensorParameter& p) const {
        const SensorGroup* g = findGroup(p.groupId);
        return p.enabled && (!g || g->enabled);
    }
};
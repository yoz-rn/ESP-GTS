#include "SchedulerManager.h"
#include <esp_timer.h>

bool SchedulerManager::begin(DueHandler handler, void* ctx) {
    _handler = handler;
    _ctx = ctx;
    return xTaskCreate(taskEntry, "scheduler", 6144, this, 2, nullptr) == pdPASS;
}

void SchedulerManager::reload(int64_t now) {
    _seenRevision = _config.revision();
    _config.snapshot(_snapshot);

    Slot fresh[limits::MAX_SENSORS] = {};
    for (size_t i = 0; i < _snapshot.sensorCount; i++) {
        const SensorParameter& s = _snapshot.sensors[i];
        strlcpy(fresh[i].id, s.id, sizeof(fresh[i].id));
        fresh[i].intervalMs = _snapshot.intervalFor(s);
        fresh[i].nextMs = now;                       // baru/berubah: langsung jatuh tempo
        for (size_t j = 0; j < _slotCount; j++)
            if (strcmp(_slots[j].id, s.id) == 0 && _slots[j].intervalMs == fresh[i].intervalMs)
                fresh[i].nextMs = _slots[j].nextMs;
    }
    memcpy(_slots, fresh, sizeof(_slots));
    _slotCount = _snapshot.sensorCount;
}

// LOOP TASK

void SchedulerManager::run() {
    for (;;) {
        int64_t now = esp_timer_get_time() / 1000;   // 64-bit, tidak overflow
        if (_config.revision() != _seenRevision) reload(now);

        size_t due[limits::MAX_SENSORS];
        size_t count = 0;
        int64_t waitMs = 1000;

        for (size_t i = 0; _running && i < _slotCount; i++) {
            if (!_snapshot.isActive(_snapshot.sensors[i])) continue;
            Slot& slot = _slots[i];
            if (now >= slot.nextMs) {
                due[count++] = i;
                slot.nextMs += slot.intervalMs;
                if (slot.nextMs <= now) slot.nextMs = now + slot.intervalMs;  // jangan kejar ketinggalan
            }
            if (slot.nextMs - now < waitMs) waitMs = slot.nextMs - now;
        }
        if (count) _handler(_snapshot, due, count, _ctx);
        vTaskDelay(pdMS_TO_TICKS(waitMs));
    }
}
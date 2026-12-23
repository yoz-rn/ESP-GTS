#pragma once
#include <atomic>
#include "../config/ConfigurationManager.h"

class SchedulerManager {
public:
    // due[] = indeks sensor di cfg yang jatuh tempo pada saat yang sama
    using DueHandler = void (*)(const DeviceConfig& cfg, const size_t* due, size_t count, void* ctx);

    explicit SchedulerManager(ConfigurationManager& config) : _config(config) {}
    bool begin(DueHandler handler, void* ctx);
    void start() { _running = true; }
    void stop()  { _running = false; }
    bool isRunning() const { return _running; }
private:
    struct Slot { char id[limits::ID_LEN]; uint32_t intervalMs; int64_t nextMs; };
    static void taskEntry(void* arg) { static_cast<SchedulerManager*>(arg)->run(); }
    void run();
    void reload(int64_t now);

    ConfigurationManager& _config;
    DeviceConfig _snapshot;
    Slot _slots[limits::MAX_SENSORS] = {};
    size_t _slotCount = 0;
    uint32_t _seenRevision = UINT32_MAX;
    std::atomic<bool> _running{false};
    DueHandler _handler = nullptr;
    void* _ctx = nullptr;
};
#pragma once
#include <Arduino.h>
#include "AppConfig.h"
#include "../utils/Lock.h"

class QueueManager {
public:
    bool begin();                                   // setelah LittleFS mount
    bool push(const char* json, size_t len);
    size_t peek(char* out, size_t cap);             // 0 = kosong
    void ack();                                     // terkirim: maju
    void reject(const char* json, size_t len);      // karantina lalu maju
    uint32_t pending() const { return _count; }
    uint32_t dropped() const { return _dropped; }
    bool isFull() const { return _full; }
private:
    void advance();
    void quarantine(const char* json, size_t len);
    void savePosition();
    SemaphoreHandle_t _mutex = nullptr;
    uint32_t _head = 1, _tail = 1, _count = 0, _dropped = 0;
    size_t _offset = 0, _lineBytes = 0, _bytes = 0;
    bool _full = false;
};
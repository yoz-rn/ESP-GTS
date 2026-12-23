#pragma once
#include <stdint.h>

class ReconnectPolicy {
public:
    ReconnectPolicy(uint32_t baseMs, uint32_t maxMs)
        : _baseMs(baseMs), _maxMs(maxMs), _nextMs(baseMs) {}

    // kembalikan jeda sekarang, lalu gandakan untuk berikutnya
    uint32_t nextDelayMs() {
        uint32_t current = _nextMs;
        _nextMs = (_nextMs >= _maxMs / 2) ? _maxMs : _nextMs * 2;
        return current;
    }

    // panggil saat koneksi berhasil
    void reset() { _nextMs = _baseMs; }

private:
    uint32_t _baseMs, _maxMs, _nextMs;
};
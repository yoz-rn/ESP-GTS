#pragma once
#include <Arduino.h>
#include "../models/SensorParameter.h"

namespace sim {
    constexpr float NORMAL_STEP    = 0.02f;   // ±2% rentang
    constexpr float TREND_STEP     = 0.01f;
    constexpr float TREND_NOISE    = 0.003f;
    constexpr float ANOMALY_CHANCE = 0.10f;
}

class SensorSimulator {
public:
    float next(size_t index, const SensorParameter& p);   // index < MAX_SENSORS
private:
    struct State { char id[limits::ID_LEN]; float value; int8_t dir; };
    State _states[limits::MAX_SENSORS] = {};
};
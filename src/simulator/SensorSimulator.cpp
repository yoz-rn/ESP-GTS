#include "SensorSimulator.h"

static float rand01() { return esp_random() / (float)UINT32_MAX; }
static float randBetween(float a, float b) { return a + (b - a) * rand01(); }

float SensorSimulator::next(size_t index, const SensorParameter& p) {
    State& st = _states[index];
    const float range = p.maxValue - p.minValue;

    if (strcmp(st.id, p.id) != 0) {                    // sensor baru di slot ini
        strlcpy(st.id, p.id, sizeof(st.id));
        st.value = p.minValue + range * randBetween(0.3f, 0.7f);
        st.dir = 1;
    }

    if (p.mode == SimMode::Trending) {
        st.value += range * (st.dir * sim::TREND_STEP +
                             randBetween(-sim::TREND_NOISE, sim::TREND_NOISE));
        if (st.value >= p.maxValue) st.dir = -1;
        if (st.value <= p.minValue) st.dir = 1;
    } else {
        st.value += range * randBetween(-sim::NORMAL_STEP, sim::NORMAL_STEP);
    }
    st.value = constrain(st.value, p.minValue, p.maxValue);

    if (p.mode == SimMode::Anomaly && rand01() < sim::ANOMALY_CHANCE) {
        const bool high = rand01() < 0.5f;
        const float offset = p.allowOutOfRange ? range * randBetween(0.1f, 0.3f)
                                               : -range * randBetween(0.0f, 0.02f);
        return high ? p.maxValue + offset : p.minValue - offset;  // st.value tidak diubah
    }
    return st.value;
}
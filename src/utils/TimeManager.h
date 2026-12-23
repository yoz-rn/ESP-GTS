#pragma once
#include <time.h>
#include <esp_sntp.h>
#include <esp_idf_version.h>

inline bool isoUtcNow(char* out, size_t size) {
    time_t now = time(nullptr);
    if (now < 1700000000) return false;
    struct tm t;
    gmtime_r(&now, &t);
    return strftime(out, size, "%Y-%m-%dT%H:%M:%SZ", &t) > 0;
}

inline void startNtp() {
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 1, 0)
    esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, "pool.ntp.org");
    esp_sntp_init();
#else
    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_setservername(0, "pool.ntp.org");
    sntp_init();
#endif
}
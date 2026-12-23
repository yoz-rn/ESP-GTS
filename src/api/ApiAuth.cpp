#include "ApiAuth.h"
#include <nvs.h>

bool ApiAuth::begin() {
    nvs_handle_t h;
    if (nvs_open("api", NVS_READWRITE, &h) != ESP_OK) return false;

    size_t len = sizeof(_key);
    bool ok = nvs_get_str(h, "key", _key, &len) == ESP_OK;
    if (!ok) {                                      // boot pertama
        for (int i = 0; i < 4; i++)
            snprintf(_key + i * 8, 9, "%08lx", (unsigned long)esp_random());
        ok = nvs_set_str(h, "key", _key) == ESP_OK && nvs_commit(h) == ESP_OK;
    }
    nvs_close(h);

    if (ok) Serial.printf("[Auth] API key: %s\n", _key);   // sementara, untuk pengembangan
    else _key[0] = '\0';
    return ok;
}

bool ApiAuth::check(AsyncWebServerRequest* req) const {
    if (!_key[0] || !req->hasHeader("Authorization")) return false;
    const String& h = req->header("Authorization");
    if (!h.startsWith("Bearer ") || h.length() != 7 + 32) return false;
    uint8_t diff = 0;                               // waktu banding konstan
    for (int i = 0; i < 32; i++) diff |= h[7 + i] ^ _key[i];
    return diff == 0;
}

ArRequestHandlerFunction ApiAuth::secured(ArRequestHandlerFunction handler) const {
    return [this, handler](AsyncWebServerRequest* req) {
        if (!check(req)) {
            req->send(401, "application/json", "{\"success\":false,\"message\":\"Unauthorized\"}");
            return;
        }
        handler(req);
    };
}
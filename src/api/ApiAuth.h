#pragma once
#include <ESPAsyncWebServer.h>

class ApiAuth {
public:
    bool begin();                                   // setelah Wi-Fi aktif
    ArRequestHandlerFunction secured(ArRequestHandlerFunction handler) const;
private:
    bool check(AsyncWebServerRequest* req) const;
    char _key[33] = {};                             // 32 karakter hex
};
#pragma once
#include "ITransport.h"

class HttpTransport : public ITransport {
public:
    explicit HttpTransport(const char* url) : _url(url) {}
    bool begin() override;
    void end() override { _ready = false; }
    bool isReady() const override { return _ready; }
    StartResult send(const char* payload, size_t len, uint32_t token) override;
private:
    const char* _url;
    bool _ready = false;
};
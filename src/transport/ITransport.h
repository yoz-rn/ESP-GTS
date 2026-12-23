#pragma once
#include <stddef.h>
#include <stdint.h>

enum class SendResult  : uint8_t { Delivered, Retry, Rejected };
enum class StartResult : uint8_t { Accepted, NotReady, NotImplemented };
using SendCallback = void (*)(uint32_t token, SendResult result, void* ctx);

class ITransport {
public:
    virtual ~ITransport() = default;
    virtual bool begin() = 0;
    virtual void end() = 0;
    virtual bool isReady() const = 0;
    virtual StartResult send(const char* payload, size_t len, uint32_t token) = 0;
    void onResult(SendCallback cb, void* ctx) { _cb = cb; _ctx = ctx; }
    virtual void cancel() {}
protected:
    void report(uint32_t token, SendResult r) { if (_cb) _cb(token, r, _ctx); }
private:
    SendCallback _cb = nullptr;
    void* _ctx = nullptr;
};
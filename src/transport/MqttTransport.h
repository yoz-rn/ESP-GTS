#pragma once
#include <atomic>
#include <esp_timer.h>
#include <mqtt_client.h>
#include "ITransport.h"
#include "../utils/ReconnectPolicy.h"

class MqttTransport : public ITransport {
    
    public:
    // explicit MqttTransport(const char* uri) : _uri(uri) {}
    bool begin() override;
    void end() override;
    bool isReady() const override { return _connected; }
    void cancel() override { _pending = 0; }

    StartResult send(const char* payload, size_t len, uint32_t token) override;
    MqttTransport(const char* uri, const char* topic) : _uri(uri), _topic(topic) {}

private:
    static void onEvent(void* arg, esp_event_base_t base, int32_t id, void* data);
    static void onTimer(void* arg);
    void complete(int msgId, SendResult result);

    const char* _uri;
    const char* _topic;
    uint32_t _token = 0;

    std::atomic<int> _pending{0};   // 0 = bebas, -1 = sedang publish, >0 = menunggu PUBACK
    std::atomic<int> _acked{0};
    std::atomic<bool> _connected{false};

    esp_mqtt_client_handle_t _client = nullptr;
    esp_timer_handle_t _timer = nullptr;
    ReconnectPolicy _policy{5000, 300000};
};
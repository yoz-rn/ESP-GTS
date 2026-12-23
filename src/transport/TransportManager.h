#pragma once
#include <atomic>
#include "ITransport.h"
#include "../network/NetworkManager.h"
#include "../queue/QueueManager.h"
#include "../utils/ReconnectPolicy.h"

class TransportManager {
public:
    TransportManager(QueueManager& queue, NetworkManager& network, ITransport& transport)
        : _queue(queue), _network(network), _transport(transport) {}
    bool begin();
private:
    static void taskEntry(void* arg) { static_cast<TransportManager*>(arg)->run(); }
    static void onResult(uint32_t token, SendResult result, void* ctx);
    void run();

    QueueManager& _queue;
    NetworkManager& _network;
    ITransport& _transport;
    ReconnectPolicy _retry{5000, 300000};
    TaskHandle_t _task = nullptr;
    std::atomic<uint32_t> _token{0};
    std::atomic<SendResult> _result{SendResult::Retry};
    char _buf[RECORD_MAX_BYTES] = {};
};
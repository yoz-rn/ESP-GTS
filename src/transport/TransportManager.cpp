#include "TransportManager.h"

bool TransportManager::begin() {
    _transport.onResult(&TransportManager::onResult, this);
    return xTaskCreate(taskEntry, "transport", 8192, this, 1, &_task) == pdPASS;
}

void TransportManager::onResult(uint32_t token, SendResult result, void* ctx) {
    auto* self = static_cast<TransportManager*>(ctx);
    if (token != self->_token) return;          // hasil lama, abaikan
    self->_result = result;
    xTaskNotifyGive(self->_task);
}

void TransportManager::run() {
    bool started = false;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(200));          // jeda antar pengiriman
        if (!_network.isSTAConnected()) continue;
        if (!started) started = _transport.begin();
        if (!started || !_transport.isReady()) continue;

        size_t len = _queue.peek(_buf, sizeof(_buf));
        if (!len) { vTaskDelay(pdMS_TO_TICKS(1000)); continue; }

        ulTaskNotifyTake(pdTRUE, 0);             // buang notifikasi lama
        _result = SendResult::Retry;
        StartResult s = _transport.send(_buf, len, ++_token);
        if (s == StartResult::Accepted && !ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(10000))) {
            _transport.cancel();                 // tidak ada jawaban
        }

        if (_result == SendResult::Delivered)     { _queue.ack(); _retry.reset(); }
        else if (_result == SendResult::Rejected) { _queue.reject(_buf, len); _retry.reset(); }
        else vTaskDelay(pdMS_TO_TICKS(_retry.nextDelayMs()));
    }
}
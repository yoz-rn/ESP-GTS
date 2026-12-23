#include "MqttTransport.h"
#include <esp_idf_version.h>

bool MqttTransport::begin() {
    if (_client) return true;

    esp_timer_create_args_t args = {};
    args.callback = &MqttTransport::onTimer;
    args.arg = this;
    args.name = "mqtt-reconnect";
    if (esp_timer_create(&args, &_timer) != ESP_OK) return false;

    esp_mqtt_client_config_t cfg = {};
#if ESP_IDF_VERSION_MAJOR >= 5          // nama field berbeda antar versi
    cfg.broker.address.uri = _uri;
    cfg.network.disable_auto_reconnect = true;
#else
    cfg.uri = _uri;
    cfg.disable_auto_reconnect = true;
#endif

    _client = esp_mqtt_client_init(&cfg);
    if (!_client) return false;
    esp_mqtt_client_register_event(_client, MQTT_EVENT_ANY, &MqttTransport::onEvent, this);
    return esp_mqtt_client_start(_client) == ESP_OK;
}

void MqttTransport::end() {
    if (_timer)  { esp_timer_stop(_timer); esp_timer_delete(_timer); _timer = nullptr; }
    if (_client) { esp_mqtt_client_destroy(_client); _client = nullptr; }
    _connected = false;
}

void MqttTransport::onEvent(void* arg, esp_event_base_t, int32_t id, void* data) {
    auto* self  = static_cast<MqttTransport*>(arg);
    auto  event = static_cast<esp_mqtt_event_handle_t>(data);

    if (id == MQTT_EVENT_CONNECTED) {
        self->_connected = true;
        self->_policy.reset();
    } else if (id == MQTT_EVENT_PUBLISHED) {
        self->_acked = event->msg_id;
        self->complete(event->msg_id, SendResult::Delivered);
    } else if (id == MQTT_EVENT_DISCONNECTED) {
        self->_connected = false;
        int pending = self->_pending;
        if (pending > 0) self->complete(pending, SendResult::Retry);
        esp_timer_start_once(self->_timer,
                             (uint64_t)self->_policy.nextDelayMs() * 1000);
    }
}

void MqttTransport::onTimer(void* arg) {
    esp_mqtt_client_reconnect(static_cast<MqttTransport*>(arg)->_client);
}

StartResult MqttTransport::send(const char* payload, size_t len, uint32_t token) {
    if (!_connected || !payload) return StartResult::NotReady;

    int idle = 0;
    if (!_pending.compare_exchange_strong(idle, -1)) return StartResult::NotReady;
    _token = token;
    _acked = 0;

    int id = esp_mqtt_client_publish(_client, _topic, payload, (int)len, 1, 0); // QoS 1
    if (id <= 0) { _pending = 0; return StartResult::NotReady; }
    _pending = id;

    // PUBACK atau putus koneksi bisa terjadi sebelum baris di atas
    if (_acked == id)     complete(id, SendResult::Delivered);
    else if (!_connected) complete(id, SendResult::Retry);
    return StartResult::Accepted;
}

void MqttTransport::complete(int msgId, SendResult result) {
    uint32_t token = _token;
    if (_pending.compare_exchange_strong(msgId, 0)) report(token, result); // hanya sekali
}
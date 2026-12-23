#include "HttpTransport.h"
#include <esp_http_client.h>

bool HttpTransport::begin() {
    _ready = _url != nullptr && _url[0] != '\0';
    return _ready;
}

StartResult HttpTransport::send(const char* payload, size_t len, uint32_t token) {
    if (!_ready || !payload) return StartResult::NotReady;

    esp_http_client_config_t cfg = {};
    cfg.url = _url;
    cfg.method = HTTP_METHOD_POST;
    cfg.timeout_ms = 5000;

    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (!client) return StartResult::NotReady;
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_post_field(client, payload, (int)len);

    esp_err_t err = esp_http_client_perform(client);   // blocking
    int code = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);

    SendResult result = SendResult::Retry;
    if (err == ESP_OK && code >= 200 && code < 300) result = SendResult::Delivered;
    else if (err == ESP_OK && (code == 400 || code == 422)) result = SendResult::Rejected;

    report(token, result);
    return StartResult::Accepted;
}
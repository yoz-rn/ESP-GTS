#include "NetworkManager.h"
#include <esp_wifi.h>
#include <esp_event.h>

bool NetworkManager::initDriver() {
    if (esp_netif_init() != ESP_OK) return false;

    esp_err_t err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) return false; // sudah ada = aman

    _apNetif  = esp_netif_create_default_wifi_ap();
    _staNetif = esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    
    if (esp_wifi_init(&cfg) != ESP_OK) return false;
    esp_timer_create_args_t args = {};
    args.callback = &NetworkManager::onTimer;
    args.arg = this;
    args.name = "wifi-reconnect";

    return esp_timer_create(&args, &_timer) == ESP_OK
        && esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &onEvent, this) == ESP_OK
        && esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &onEvent, this) == ESP_OK
        && esp_wifi_set_storage(WIFI_STORAGE_RAM) == ESP_OK;
}

bool NetworkManager::beginAP() {
    if (!_ssid || !_password || strlen(_password) < 8) return false;
    if (!initDriver()) return false;

    wifi_config_t ap = {};
    strlcpy((char*)ap.ap.ssid, _ssid, sizeof(ap.ap.ssid));
    strlcpy((char*)ap.ap.password, _password, sizeof(ap.ap.password));
    ap.ap.max_connection = 4;
    ap.ap.authmode = WIFI_AUTH_WPA2_PSK;

    return esp_wifi_set_mode(WIFI_MODE_APSTA) == ESP_OK
        && esp_wifi_set_config(WIFI_IF_AP, &ap) == ESP_OK
        && esp_wifi_start() == ESP_OK;
}

IPAddress NetworkManager::getIP() const {
    esp_netif_ip_info_t info = {};
    esp_netif_get_ip_info(_apNetif, &info);
    return IPAddress(info.ip.addr);
}

bool NetworkManager::saveCredentials(const char* ssid, const char* password) {
    nvs_handle_t h;
    if (nvs_open("wifi-config", NVS_READWRITE, &h) != ESP_OK) return false;
    bool ok = nvs_set_str(h, "ssid", ssid) == ESP_OK
           && nvs_set_str(h, "password", password) == ESP_OK
           && nvs_commit(h) == ESP_OK;
    nvs_close(h);
    return ok;
}

bool NetworkManager::loadCredentials(wifi_config_t& cfg) {
    nvs_handle_t h;
    if (nvs_open("wifi-config", NVS_READONLY, &h) != ESP_OK) return false;
    char ssid[33] = {}, pass[65] = {};
    size_t ssidLen = sizeof(ssid), passLen = sizeof(pass);
    bool ok = nvs_get_str(h, "ssid", ssid, &ssidLen) == ESP_OK
           && nvs_get_str(h, "password", pass, &passLen) == ESP_OK;
    nvs_close(h);
    if (!ok || ssid[0] == '\0') return false;
    memcpy(cfg.sta.ssid, ssid, sizeof(cfg.sta.ssid));
    memcpy(cfg.sta.password, pass, sizeof(cfg.sta.password));
    return true;
}

bool NetworkManager::beginSTA() {
    wifi_config_t sta = {};
    if (!loadCredentials(sta)) return false;
    if (esp_wifi_set_config(WIFI_IF_STA, &sta) != ESP_OK) return false;

    _autoReconnect = true;
    _policy.reset();
    if (esp_wifi_connect() != ESP_OK) scheduleReconnect();
    return true;
}

void NetworkManager::scheduleReconnect() {
    wifi_sta_list_t clients = {};
    esp_wifi_ap_get_sta_list(&clients);
    uint32_t delayMs = clients.num > 0 ? 300000 : _policy.nextDelayMs();
    esp_timer_stop(_timer);
    esp_timer_start_once(_timer, (uint64_t)delayMs * 1000);
}

void NetworkManager::onTimer(void*) { esp_wifi_connect(); }

void NetworkManager::onEvent(void* arg, esp_event_base_t base, int32_t id, void* data) {
    auto* self = static_cast<NetworkManager*>(arg);
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        // cabang STA_DISCONNECTED
        auto* ev = static_cast<wifi_event_sta_disconnected_t*>(data);
        self->_staConnected = false;
        if (ev->reason == WIFI_REASON_ASSOC_LEAVE && self->_expectLeave.exchange(false)) return;
        if (self->_prov == ProvisionStatus::Testing) self->finishProvisioning(false);
        else if (self->_autoReconnect) self->scheduleReconnect();

} else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
    self->_staConnected = true;
    self->_policy.reset();
    esp_timer_stop(self->_timer);
    self->finishProvisioning(true);   // diabaikan jika tidak sedang Testing
    }
}

void NetworkManager::leaveSTA() {
    _expectLeave = true;          // disconnect ini disengaja
    esp_wifi_disconnect();
}

bool NetworkManager::startProvisioning(const char* ssid, const char* password) {
    if (_prov == ProvisionStatus::Testing) return false;
    if (!ssid[0] || strlen(ssid) > 32 || strlen(password) > 63) return false;
    strlcpy(_candSsid, ssid, sizeof(_candSsid));
    strlcpy(_candPass, password, sizeof(_candPass));

    _autoReconnect = false;       // reconnect tidak boleh mengganggu pengujian
    esp_timer_stop(_timer);
    leaveSTA();
    _prov = ProvisionStatus::Testing;

    wifi_config_t cfg = {};
    memcpy(cfg.sta.ssid, _candSsid, sizeof(cfg.sta.ssid));
    memcpy(cfg.sta.password, _candPass, sizeof(cfg.sta.password));
    esp_timer_start_once(_provTimer, 15000000);   // 15 detik
    if (esp_wifi_set_config(WIFI_IF_STA, &cfg) != ESP_OK || esp_wifi_connect() != ESP_OK)
        finishProvisioning(false);
    return true;
}

void NetworkManager::finishProvisioning(bool ok) {
    ProvisionStatus expected = ProvisionStatus::Testing;
    auto result = ok ? ProvisionStatus::Success : ProvisionStatus::Failed;
    if (!_prov.compare_exchange_strong(expected, result)) return;   // hanya sekali
    esp_timer_stop(_provTimer);

    if (ok) {
        if (!saveCredentials(_candSsid, _candPass)) _prov = ProvisionStatus::Failed;
        _autoReconnect = true;
    } else {
        beginSTA();               // kembali ke kredensial lama
    }
}

void NetworkManager::onProvisionTimeout(void* arg) {
    auto* self = static_cast<NetworkManager*>(arg);
    self->leaveSTA();
    self->finishProvisioning(false);
}

void NetworkManager::defer(DeferredOp op) {
    _op = op;
    esp_timer_stop(_opTimer);
    esp_timer_start_once(_opTimer, 300000);
}

void NetworkManager::onDeferred(void* arg) {
    auto* self = static_cast<NetworkManager*>(arg);
    DeferredOp op = self->_op.exchange(DeferredOp::None);
    if (op == DeferredOp::Disconnect) self->disconnectSTA();
    if (op == DeferredOp::Forget)     self->forgetCredentials();
}

void NetworkManager::disconnectSTA() {
    _autoReconnect = false;
    esp_timer_stop(_timer);
    esp_timer_stop(_provTimer);
    ProvisionStatus testing = ProvisionStatus::Testing;
    _prov.compare_exchange_strong(testing, ProvisionStatus::Failed);
    leaveSTA();
}

void NetworkManager::forgetCredentials() {
    disconnectSTA();
    nvs_handle_t h;
    if (nvs_open("wifi-config", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_erase_key(h, "ssid");
    nvs_erase_key(h, "password");
    nvs_commit(h);
    nvs_close(h);
}

bool NetworkManager::reconnectSaved() {
    if (_staConnected || _prov == ProvisionStatus::Testing) return false;
    esp_timer_stop(_timer);
    return beginSTA();
}

String NetworkManager::savedSSID() {
    wifi_config_t cfg = {};
    if (!loadCredentials(cfg)) return "";
    char ssid[33] = {};
    memcpy(ssid, cfg.sta.ssid, 32);
    return ssid;
}

IPAddress NetworkManager::getSTAIP() const {
    esp_netif_ip_info_t info = {};
    esp_netif_get_ip_info(_staNetif, &info);
    return IPAddress(info.ip.addr);
}
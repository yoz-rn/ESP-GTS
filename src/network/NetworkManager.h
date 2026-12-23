#pragma once
#include <Arduino.h>
#include <esp_netif.h>
#include <atomic>
#include <nvs.h>

#include "../utils/ReconnectPolicy.h"

enum class ProvisionStatus : uint8_t { Idle, Testing, Success, Failed };
enum class DeferredOp : uint8_t { None, Disconnect, Forget };

class NetworkManager {
public:
    NetworkManager(const char* ssid, const char* password)
        : _ssid(ssid), _password(password) {}
    bool beginAP();
    IPAddress getIP() const;

    bool beginSTA();                       // tidak blocking
    bool saveCredentials(const char* ssid, const char* password);
    bool isSTAConnected() const { return _staConnected; }

    bool startProvisioning(const char* ssid, const char* password);
    ProvisionStatus provisionStatus() const { return _prov; }

    void requestDisconnect() { defer(DeferredOp::Disconnect); }
    void requestForget()     { defer(DeferredOp::Forget); }
    bool reconnectSaved();
    String savedSSID();
    IPAddress getSTAIP() const;

private:
    bool initDriver();
    const char* _ssid;
    const char* _password;
    esp_netif_t* _apNetif = nullptr;
    esp_netif_t* _staNetif = nullptr;

    bool loadCredentials(wifi_config_t& cfg);
    void scheduleReconnect();
    static void onEvent(void* arg, esp_event_base_t base, int32_t id, void* data);
    static void onTimer(void* arg);

    std::atomic<bool> _staConnected{false};
    std::atomic<bool> _autoReconnect{false};
    ReconnectPolicy _policy{15000, 300000};
    esp_timer_handle_t _timer = nullptr;

    void leaveSTA();
    void finishProvisioning(bool ok);
    static void onProvisionTimeout(void* arg);

    void defer(DeferredOp op);
    void disconnectSTA();
    void forgetCredentials();
    static void onDeferred(void* arg);

    std::atomic<ProvisionStatus> _prov{ProvisionStatus::Idle};
    std::atomic<bool> _expectLeave{false};
    char _candSsid[33] = {}, _candPass[65] = {};
    esp_timer_handle_t _provTimer = nullptr;
    std::atomic<DeferredOp> _op{DeferredOp::None};
    esp_timer_handle_t _opTimer = nullptr;
};
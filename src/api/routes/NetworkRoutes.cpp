#include <ESPAsyncWebServer.h>
#include "../../network/NetworkManager.h"
#include "ArduinoJson.h"
#include "../ApiAuth.h"

void registerNetworkRoutes(AsyncWebServer& server, NetworkManager& net, const ApiAuth& auth) {
    server.on("/api/v1/network/wifi/provision", HTTP_POST, auth.secured([&net](AsyncWebServerRequest* req) {
        if (!req->hasParam("ssid", true) || !req->hasParam("password", true)) {
            req->send(400, "application/json", "{\"success\":false,\"message\":\"Data kurang\"}");
            return;
        }
        bool ok = net.startProvisioning(req->getParam("ssid", true)->value().c_str(),
                                        req->getParam("password", true)->value().c_str());
        req->send(ok ? 200 : 409, "application/json",
                  ok ? "{\"success\":true,\"message\":\"Menguji koneksi\"}"
                     : "{\"success\":false,\"message\":\"Ditolak\"}");
    }));

    server.on("/api/v1/network/status", HTTP_GET, auth.secured([&net](AsyncWebServerRequest* req) {
        static const char* names[] = {"IDLE", "TESTING", "SUCCESS", "FAILED"};
        JsonDocument doc;
        doc["success"] = true;
        JsonObject data = doc["data"].to<JsonObject>();
        data["status"] = names[(int)net.provisionStatus()];
        data["staConnected"] = net.isSTAConnected();
        data["staIP"] = net.isSTAConnected() ? net.getSTAIP().toString() : String("");
        data["savedSSID"] = net.savedSSID();
        String out;
        serializeJson(doc, out);
        req->send(200, "application/json", out);
    }));

    server.on("/api/v1/network/wifi/disconnect", HTTP_POST, 
        auth.secured([&net](AsyncWebServerRequest* req) {
        net.requestDisconnect();
        req->send(200, "application/json", "{\"success\":true}");
    }));

    server.on("/api/v1/network/wifi/forget", HTTP_POST,
        auth.secured([&net](AsyncWebServerRequest* req) {
        net.requestForget();
        req->send(200, "application/json", "{\"success\":true}");
    }));

    server.on("/api/v1/network/wifi/reconnect", HTTP_POST, auth.secured([&net](AsyncWebServerRequest* req) {
        bool ok = net.reconnectSaved();
        req->send(ok ? 200 : 409, "application/json",
                ok ? "{\"success\":true}" : "{\"success\":false}");
    }));
}
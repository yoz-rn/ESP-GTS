#include "ApiServer.h"
#include <LittleFS.h>

void ApiServer::begin(bool serveWeb) {
    registerNetworkRoutes(_server, _network, _auth); // route API dulu
    if (!_auth.begin()) Serial.println("[Api] Auth gagal, API terkunci");

    if (serveWeb) {                             // file statis terakhir
        _server.serveStatic("/", LittleFS, "/webapp/").setDefaultFile("index.html");
    }
    _server.begin();

}
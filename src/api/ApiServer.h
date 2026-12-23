#pragma once
#include <ESPAsyncWebServer.h>
#include "../network/NetworkManager.h"
#include "ApiAuth.h"


void registerNetworkRoutes(AsyncWebServer& server, NetworkManager& net, const ApiAuth& auth);

class ApiServer {
public:
    explicit ApiServer(NetworkManager& network) : _network(network) {}
    void begin(bool serveWeb);
private:
    AsyncWebServer _server{80};
    NetworkManager& _network;
    ApiAuth _auth;
};
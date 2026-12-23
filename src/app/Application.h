#pragma once
#include "../api/ApiServer.h"
#include "../config/ConfigurationManager.h"
#include "../network/NetworkManager.h"
#include "../queue/QueueManager.h"
#include "../scheduler/SchedulerManager.h"
#include "../simulator/SensorSimulator.h"
#include "../telemetry/TelemetryManager.h"

#include "../transport/HttpTransport.h"
#include "../transport/MqttTransport.h"
#include "../transport/TransportManager.h"

class Application {
public:
    Application();
    bool begin();
private:
    ConfigurationManager _config;
    QueueManager _queue;
    TelemetryManager _telemetry;
    SensorSimulator _simulator;
    SchedulerManager _scheduler{_config};
    NetworkManager _network;      // sebelum _api
    HttpTransport _http{HTTP_URL};
    MqttTransport _mqtt{MQTT_URI, MQTT_TOPIC};
    TransportManager _transport{_queue, _network,
    TRANSPORT_PROTOCOL == Protocol::Http ? static_cast<ITransport&>(_http)
                                         : static_cast<ITransport&>(_mqtt)};
    ApiServer _api;
};
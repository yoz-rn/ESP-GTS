#pragma once
#include <stddef.h>
#include <stdint.h>

namespace limits {
    constexpr size_t MAX_SENSORS = 16;
    constexpr size_t MAX_GROUPS  = 4;
    constexpr size_t ID_LEN      = 24;
    constexpr size_t NAME_LEN    = 32;
    constexpr size_t UNIT_LEN    = 12;
}

constexpr uint32_t DEFAULT_INTERVAL_MS = 10000;   // sementara (TBD-03)
constexpr uint32_t MIN_INTERVAL_MS = 1000;
constexpr uint32_t MAX_INTERVAL_MS = 86400000;   // 24 jam

constexpr const char* DEVICE_ID = "ESP32-SGMS-001";   // sementara
constexpr const char* ISLAND_ID = "ISLAND-001";       // sementara
constexpr size_t   RECORD_MAX_BYTES = 2048;
constexpr uint32_t SEQ_BLOCK = 100;


constexpr size_t QUEUE_MAX_BYTES    = 512 * 1024;
constexpr size_t QUEUE_SEGMENT_SIZE = 16 * 1024;
constexpr size_t REJECTED_MAX_BYTES = 16 * 1024;

enum class Protocol : uint8_t { Http, Mqtt };
constexpr Protocol    TRANSPORT_PROTOCOL = Protocol::Http;
constexpr const char* HTTP_URL   = "http://192.168.1.10:8000/api/v1/telemetry";
constexpr const char* MQTT_URI   = "mqtt://192.168.1.10:1883";
constexpr const char* MQTT_TOPIC = "sgms/telemetry/ESP32-SGMS-001";
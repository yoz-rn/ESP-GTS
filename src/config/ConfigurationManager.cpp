#include "ConfigurationManager.h"
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <cmath>
#include <ctype.h>
#include "../utils/Lock.h"

static const char* CONFIG_PATH = "/config/config.json";
static const char* CONFIG_TMP  = "/config/config.tmp";

namespace {
bool validText(const char* s, size_t cap) { return strnlen(s, cap) < cap; }
bool validId(const char* s) {
    size_t n = strnlen(s, limits::ID_LEN);
    if (n == 0 || n >= limits::ID_LEN) return false;
    for (size_t i = 0; i < n; i++)
        if (!isalnum((unsigned char)s[i]) && s[i] != '_' && s[i] != '-') return false;
    return true;
}
bool validInterval(uint32_t ms) {
    return ms == 0 || (ms >= MIN_INTERVAL_MS && ms <= MAX_INTERVAL_MS);
}
template <size_t N> bool copyText(char (&dst)[N], const char* src) {
    return strlcpy(dst, src, N) < N;
}
template <typename T> int indexOf(const T* items, size_t count, const char* id) {
    for (size_t i = 0; i < count; i++)
        if (strcmp(items[i].id, id) == 0) return (int)i;
    return -1;
}
template <typename T, size_t N> ConfigError put(T (&items)[N], size_t& count, const T& item) {
    int i = indexOf(items, count, item.id);
    if (i >= 0) { items[i] = item; return ConfigError::None; }
    if (count >= N) return ConfigError::Full;
    items[count++] = item;
    return ConfigError::None;
}
template <typename T> ConfigError erase(T* items, size_t& count, const char* id) {
    int i = indexOf(items, count, id);
    if (i < 0) return ConfigError::NotFound;
    for (size_t j = i; j + 1 < count; j++) items[j] = items[j + 1];
    count--;
    return ConfigError::None;
}
}  // namespace

bool ConfigurationManager::begin() {
    _mutex = xSemaphoreCreateMutex();
    if (!_mutex) return false;
    if (!LittleFS.exists(CONFIG_PATH)) {
        loadDefaults();
        save();
    } else if (!load()) {
        LittleFS.rename(CONFIG_PATH, "/config/config.bad");
        _config.groupCount = _config.sensorCount = 0;
        loadDefaults();
        save();
    }
    return true;
}

ConfigError ConfigurationManager::upsertGroup(const SensorGroup& g) {
    if (!validId(g.id)) return ConfigError::InvalidId;
    if (!validText(g.name, sizeof(g.name))) return ConfigError::InvalidText;
    if (!validInterval(g.intervalMs)) return ConfigError::InvalidInterval;
    Lock lock(_mutex);
    ConfigError e = put(_config.groups, _config.groupCount, g);
    if (e == ConfigError::None) _revision++;
    return e;
}

ConfigError ConfigurationManager::upsertSensor(const SensorParameter& s) {
    if (!validId(s.id)) return ConfigError::InvalidId;
    if (!validText(s.name, sizeof(s.name)) || !validText(s.unit, sizeof(s.unit)) ||
        !validText(s.groupId, sizeof(s.groupId))) return ConfigError::InvalidText;
    if (!std::isfinite(s.minValue) || !std::isfinite(s.maxValue) || s.minValue >= s.maxValue)
        return ConfigError::InvalidRange;
    if (!validInterval(s.intervalMs)) return ConfigError::InvalidInterval;
    Lock lock(_mutex);
    if (!_config.findGroup(s.groupId)) return ConfigError::GroupNotFound;
    ConfigError e = put(_config.sensors, _config.sensorCount, s);
    if (e == ConfigError::None) _revision++;
    return e;
}

ConfigError ConfigurationManager::removeSensor(const char* id) {
    Lock lock(_mutex);
    ConfigError e = erase(_config.sensors, _config.sensorCount, id);
    if (e == ConfigError::None) _revision++;
    return e;
}

ConfigError ConfigurationManager::removeGroup(const char* id) {
    Lock lock(_mutex);
    for (size_t i = 0; i < _config.sensorCount; i++)
        if (strcmp(_config.sensors[i].groupId, id) == 0) return ConfigError::InUse;
    ConfigError e = erase(_config.groups, _config.groupCount, id);
    if (e == ConfigError::None) _revision++;
    return e;
}

void ConfigurationManager::snapshot(DeviceConfig& out) const {
    Lock lock(_mutex);
    out = _config;
}

bool ConfigurationManager::save() {
    JsonDocument doc;
    {
        Lock lock(_mutex);
        doc["version"] = _config.version;
        JsonArray groups = doc["groups"].to<JsonArray>();
        for (size_t i = 0; i < _config.groupCount; i++) {
            SensorGroup& g = _config.groups[i];
            JsonObject o = groups.add<JsonObject>();
            o["id"] = g.id;  o["name"] = g.name;
            o["intervalMs"] = g.intervalMs;  o["enabled"] = g.enabled;
        }
        JsonArray sensors = doc["sensors"].to<JsonArray>();
        for (size_t i = 0; i < _config.sensorCount; i++) {
            SensorParameter& s = _config.sensors[i];
            JsonObject o = sensors.add<JsonObject>();
            o["id"] = s.id;  o["name"] = s.name;  o["unit"] = s.unit;
            o["group"] = s.groupId;  o["min"] = s.minValue;  o["max"] = s.maxValue;
            o["intervalMs"] = s.intervalMs;  o["mode"] = (uint8_t)s.mode;
            o["enabled"] = s.enabled;  o["anomalyOut"] = s.allowOutOfRange;
        }
    }
    LittleFS.mkdir("/config");
    File f = LittleFS.open(CONFIG_TMP, "w");
    if (!f) return false;
    bool ok = serializeJson(doc, f) == measureJson(doc);
    f.close();
    return ok && LittleFS.rename(CONFIG_TMP, CONFIG_PATH);
}

bool ConfigurationManager::load() {
    File f = LittleFS.open(CONFIG_PATH, "r");
    if (!f) return false;
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, f);
    f.close();
    if (err || doc["version"].as<uint16_t>() != _config.version) return false;

    for (JsonObject o : doc["groups"].as<JsonArray>()) {
        SensorGroup g;
        if (!copyText(g.id, o["id"] | "") || !copyText(g.name, o["name"] | "")) return false;
        g.intervalMs = o["intervalMs"] | 0u;
        g.enabled = o["enabled"] | true;
        if (upsertGroup(g) != ConfigError::None) return false;
    }
    for (JsonObject o : doc["sensors"].as<JsonArray>()) {
        SensorParameter s;
        if (!copyText(s.id, o["id"] | "") || !copyText(s.name, o["name"] | "") ||
            !copyText(s.unit, o["unit"] | "") || !copyText(s.groupId, o["group"] | ""))
            return false;
        s.minValue = o["min"] | 0.0f;
        s.maxValue = o["max"] | 100.0f;
        s.intervalMs = o["intervalMs"] | 0u;
        uint8_t mode = o["mode"] | 0;
        if (mode > (uint8_t)SimMode::Anomaly) return false;
        s.mode = (SimMode)mode;
        s.enabled = o["enabled"] | true;
        s.allowOutOfRange = o["anomalyOut"] | false;
        if (upsertSensor(s) != ConfigError::None) return false;
    }
    return true;
}

void ConfigurationManager::loadDefaults() {
    SensorGroup g;
    strlcpy(g.id, "groundwater", sizeof(g.id));
    strlcpy(g.name, "Air Tanah", sizeof(g.name));
    upsertGroup(g);

    SensorParameter level;
    strlcpy(level.id, "water_level", sizeof(level.id));
    strlcpy(level.name, "Water Level", sizeof(level.name));
    strlcpy(level.unit, "m", sizeof(level.unit));
    strlcpy(level.groupId, g.id, sizeof(level.groupId));
    level.maxValue = 50;
    upsertSensor(level);

    SensorParameter temp = level;
    strlcpy(temp.id, "temperature", sizeof(temp.id));
    strlcpy(temp.name, "Temperature", sizeof(temp.name));
    strlcpy(temp.unit, "°C", sizeof(temp.unit));
    temp.minValue = 15;
    temp.maxValue = 40;
    temp.intervalMs = 30000;
    upsertSensor(temp);
}
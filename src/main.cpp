#include <Arduino.h>
#include "app/Application.h"

Application app;

void setup() {
    Serial.begin(115200);
    if (!app.begin()) Serial.println("[Main] FATAL: boot gagal");
}

void loop() {
    vTaskDelete(NULL);
}
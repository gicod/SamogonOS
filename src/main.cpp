#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ESP8266WebServer.h>
#include "config.h"
#include "wifi_manager.h"
#include "web_interface.h"
#include "storage.h"

SmartWiFiManager wifiMgr;
ESP8266WebServer server(80);
OneWire oneWire(PIN_ONE_WIRE);
DallasTemperature sensors(&oneWire);
ConfigStorage storage;

SensorConfig currentSensors[MAX_SENSORS];
int sensorCount = 0;
RelayConfig currentRelays[MAX_RELAYS];
int relayCount = 0;

// ГЛОБАЛЬНЫЙ МАССИВ ТЕМПЕРАТУР (Доступен веб-серверу через extern)
float currentTemps[MAX_SENSORS]; 

String system_status_msg = "SamogonOS Ready";

void setup() {
    Serial.begin(115200);
    storage.init();
    
    // Инициализируем массив температур значением ошибки
    for(int i=0; i<MAX_SENSORS; i++) currentTemps[i] = -999.0;

    storage.loadSensors(currentSensors, sensorCount);
    storage.loadRelays(currentRelays, relayCount);
    
    for(int i=0; i<relayCount; i++) {
        pinMode(currentRelays[i].pin, OUTPUT);
        digitalWrite(currentRelays[i].pin, currentRelays[i].state ? HIGH : LOW);
    }
    
    sensors.begin();
    sensors.setResolution(10); // Ускоряем опрос для стабильности
    
    wifiMgr.init();
    setupWebServer();
}

void loop() {
    wifiMgr.process();
    server.handleClient();

    static unsigned long lastTempRead = 0; 

    if (millis() - lastTempRead > 2000) {
        sensors.requestTemperatures();
        
        for(int i = 0; i < sensorCount; i++) {
            float t = sensors.getTempC(currentSensors[i].address);
            if (t == DEVICE_DISCONNECTED_C) {
                currentTemps[i] = -999.0;
            } else {
                currentTemps[i] = t;
            }
        }
        lastTempRead = millis();
    }
}
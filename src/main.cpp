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
OneWire oneWire(PIN_ONE_WIRE); // Теперь D2
DallasTemperature sensors(&oneWire);
ConfigStorage storage;

SensorConfig currentSensors[MAX_SENSORS];
RelayConfig currentRelays[MAX_RELAYS];
float currentTemps[MAX_SENSORS]; 

void setup() {
    Serial.begin(115200);
    storage.init();
    
    for(int i=0; i<MAX_SENSORS; i++) {
        currentTemps[i] = -999.0;
        currentSensors[i].enabled = false;
    }
    
    // Инициализация единственного реле
    currentRelays[0].pin = PIN_RELAY_1; // D1
    currentRelays[0].enabled = false;
    currentRelays[0].state = false;

    storage.loadSensors(currentSensors);
    storage.loadRelays(currentRelays);
    
    if(currentRelays[0].enabled) {
        pinMode(PIN_RELAY_1, OUTPUT);
        digitalWrite(PIN_RELAY_1, currentRelays[0].state ? HIGH : LOW);
    }
    
    pinMode(PIN_BUZZER, OUTPUT); // D7

    delay(1000); 
    sensors.begin();
    // sensors.setResolution(10);
    // sensors.setResolution();
    
    wifiMgr.init();
    setupWebServer();
}

void loop() {
    wifiMgr.process();
    server.handleClient();

    static unsigned long lastTempRead = 0; 

    if (millis() - lastTempRead > 2000) {
        sensors.requestTemperatures();
        for(int i = 0; i < MAX_SENSORS; i++) {
            if(currentSensors[i].enabled) {
                float t = sensors.getTempC(currentSensors[i].address);
                currentTemps[i] = (t == DEVICE_DISCONNECTED_C) ? -999.0 : t;
            } else {
                currentTemps[i] = -999.0;
            }
        }
        lastTempRead = millis();
    }
}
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
RelayConfig currentRelays[MAX_RELAYS];
float currentTemps[MAX_SENSORS]; 

void setup() {
    Serial.begin(115200);
    delay(1000); // Ждем инициализации Serial
    Serial.println("\n\n--- Samogon OS Boot ---");

    storage.init();
    
    // 1. Инициализация по умолчанию (на случай, если EEPROM пуст)
    for(int i=0; i<MAX_SENSORS; i++) {
        currentTemps[i] = -999.0;
        currentSensors[i].enabled = false;
        for(int b=0; b<8; b++) currentSensors[i].address[b] = 0;
    }
    for(int i=0; i<MAX_RELAYS; i++) {
        currentRelays[i].enabled = false;
        currentRelays[i].state = false;
        currentRelays[i].pin = AVAILABLE_RELAY_PINS[i];
    }

    // 2. ЗАГРУЗКА ИЗ EEPROM (Перезаписывает значения выше, если данные есть)
    Serial.println("[Main] Loading configuration...");
    storage.loadSensors(currentSensors);
    storage.loadRelays(currentRelays);
    
    // 3. Применение настроек к железу
    for(int i=0; i<MAX_RELAYS; i++) {
        if(currentRelays[i].enabled) {
            pinMode(currentRelays[i].pin, OUTPUT);
            digitalWrite(currentRelays[i].pin, LOW); // Безопасное состояние при старте
            Serial.print("[Main] Relay "); Serial.print(i); Serial.println(" enabled");
        }
    }
    
    sensors.begin();
    sensors.setResolution(10);
    
    wifiMgr.init();
    setupWebServer();
    
    Serial.println("[Main] System Ready");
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
#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ESP8266WebServer.h>
#include "config.h"
#include "wifi_manager.h"
#include "web_interface.h"
#include "storage.h"
#include "sensor_manager.h"
#include "relay_controller.h"
#include "pump_controller.h"

SmartWiFiManager wifiMgr;
ESP8266WebServer server(80);
OneWire oneWire(PIN_ONE_WIRE); // D2
DallasTemperature sensors(&oneWire);
ConfigStorage storage;

SensorConfig currentSensors[MAX_SENSORS];
RelayConfig currentRelays[MAX_RELAYS];
PumpConfig currentPump;
float currentTemps[MAX_SENSORS]; 
SensorManager sensorManager(sensors, currentSensors, currentTemps);
RelayController relayController(currentRelays);
PumpController pumpController(currentPump);

void setup() {
    Serial.begin(115200);
    
    // Инициализация файловой системы (ВАЖНО: до загрузки конфига)
    storage.init();
    
    // Инициализация массивов по умолчанию
    for(int i=0; i<MAX_SENSORS; i++) {
        currentTemps[i] = -999.0;
        currentSensors[i].enabled = false;
        for(int b=0; b<8; b++) currentSensors[i].address[b] = 0;
    }
    
    currentRelays[0].pin = PIN_RELAY_1; // D1
    currentRelays[0].enabled = false;
    currentRelays[0].state = false;
    currentRelays[0].scenario.autoOn = false;
    currentRelays[0].scenario.sensorOnIdx = -1;
    currentRelays[0].scenario.tempOn = 0;
    currentRelays[0].scenario.autoOff = false;
    currentRelays[0].scenario.sensorOffIdx = -1;
    currentRelays[0].scenario.tempOff = 0;

    currentPump.enabled = false;
    currentPump.dutyPercent = 50;
    currentPump.state = false;

    // Загрузка конфигурации из LittleFS
    storage.loadConfig(currentSensors, currentRelays, currentPump);
    
    relayController.begin();
    pumpController.begin();
    
    pinMode(PIN_BUZZER, OUTPUT); // D7
    
    sensorManager.begin();
    
    wifiMgr.init();
    setupWebServer();
}

void loop() {
    wifiMgr.process();
    server.handleClient();
    pumpController.update();

    if (sensorManager.update()) {
        if (relayController.process(currentSensors, currentTemps)) {
            storage.saveConfig(currentSensors, currentRelays, currentPump);
        }
    }
}
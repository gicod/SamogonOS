#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ESP8266WebServer.h>
#include "config.h"
#include "wifi_manager.h"
#include "web_interface.h"
#include "storage.h"
#include "sensor_manager.h"
#include "heater_controller.h"
#include "pump_controller.h"
#include "buzzer_controller.h"

SmartWiFiManager wifiMgr;
ESP8266WebServer server(80);
OneWire oneWire(PIN_ONE_WIRE); // D2
DallasTemperature sensors(&oneWire);
ConfigStorage storage;

SensorConfig currentSensors[MAX_SENSORS];
HeaterConfig currentHeater;
PumpConfig currentPump;
BuzzerConfig currentBuzzer;
float currentTemps[MAX_SENSORS]; 
SensorManager sensorManager(sensors, currentSensors, currentTemps);
HeaterController heaterController(currentHeater);
PumpController pumpController(currentPump);
BuzzerController buzzerController(currentBuzzer, currentSensors, currentTemps);

void setup() {
    Serial.begin(115200);
    
    // Инициализация файловой системы (ВАЖНО: до загрузки конфига)
    storage.init();
    
    // Инициализация массивов по умолчанию
    for(int i=0; i<MAX_SENSORS; i++) {
        currentTemps[i] = -999.0;
        currentSensors[i].enabled = false;
        currentSensors[i].simulated = false;
        currentSensors[i].simulatedTemperature = 20.0;
        for(int b=0; b<8; b++) currentSensors[i].address[b] = 0;
    }
    currentSensors[TEST_SENSOR_INDEX].simulated = true;
    currentSensors[TEST_SENSOR_INDEX].address[0] = 0x28;
    for (int b = 1; b < 7; b++) {
        currentSensors[TEST_SENSOR_INDEX].address[b] = static_cast<byte>(ESP.random() & 0xFF);
    }
    currentSensors[TEST_SENSOR_INDEX].address[7] = static_cast<byte>(ESP.random() & 0xFF);
    currentSensors[TEST_SENSOR_INDEX].enabled = true;
    
    currentHeater.pin = PIN_HEATER;
    currentHeater.enabled = false;
    currentHeater.state = false;
    currentHeater.powerPercent = 100;
    currentHeater.scenario.autoOn = false;
    currentHeater.scenario.sensorOnIdx = -1;
    currentHeater.scenario.tempOn = 0;
    currentHeater.scenario.autoOff = false;
    currentHeater.scenario.sensorOffIdx = -1;
    currentHeater.scenario.tempOff = 0;

    currentPump.enabled = false;
    currentPump.dutyPercent = 50;
    currentPump.state = false;

    for (int i = 0; i < BUZZER_SCENARIO_COUNT; i++) {
        currentBuzzer.scenarios[i].enabled = false;
        currentBuzzer.scenarios[i].sensorIndex = -1;
        currentBuzzer.scenarios[i].threshold = 0;
    }

    // Загрузка конфигурации из LittleFS
    storage.loadConfig(currentSensors, currentHeater, currentPump, currentBuzzer);
    for (int i = 0; i < MAX_SENSORS; i++) {
        if (currentSensors[i].enabled && currentSensors[i].simulated) {
            currentTemps[i] = currentSensors[i].simulatedTemperature;
        }
    }
    
    heaterController.begin();
    pumpController.begin();
    buzzerController.begin();
    
    sensorManager.begin();
    
    wifiMgr.init();
    setupWebServer();
}

void loop() {
    wifiMgr.process();
    server.handleClient();
    pumpController.update();
    heaterController.update();
    buzzerController.process();

    if (sensorManager.update()) {
        if (heaterController.process(currentSensors, currentTemps)) {
            storage.saveConfig(currentSensors, currentHeater, currentPump, currentBuzzer);
        }
    }
}
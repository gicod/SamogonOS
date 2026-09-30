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
OneWire oneWire(PIN_ONE_WIRE); // D2
DallasTemperature sensors(&oneWire);
ConfigStorage storage;

SensorConfig currentSensors[MAX_SENSORS];
RelayConfig currentRelays[MAX_RELAYS];
float currentTemps[MAX_SENSORS]; 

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

    // Загрузка конфигурации из LittleFS
    storage.loadConfig(currentSensors, currentRelays);
    
    // Применяем настройки реле к пинам
    for(int i=0; i<MAX_RELAYS; i++) {
        if(currentRelays[i].enabled) {
            pinMode(currentRelays[i].pin, OUTPUT);
            digitalWrite(currentRelays[i].pin, currentRelays[i].state ? HIGH : LOW);
        }
    }
    
    pinMode(PIN_BUZZER, OUTPUT); // D7
    
    sensors.begin();
    // sensors.setResolution(10);
    
    wifiMgr.init();
    setupWebServer();
}

void loop() {
    wifiMgr.process();
    server.handleClient();

    static unsigned long lastTempRead = 0; 

    if (millis() - lastTempRead > 1000) {
        sensors.requestTemperatures();
        
        // Сначала читаем все температуры
        for(int i = 0; i < MAX_SENSORS; i++) {
            if(currentSensors[i].enabled) {
                float t = sensors.getTempC(currentSensors[i].address);
                currentTemps[i] = (t == DEVICE_DISCONNECTED_C) ? -999.0 : t;
            } else {
                currentTemps[i] = -999.0;
            }
        }

        // --- ЛОГИКА СЦЕНАРИЯ ДЛЯ РЕЛЕ ---
        for(int i=0; i<MAX_RELAYS; i++) {
            // Реле должно быть физически включено (enabled), чтобы автоматика работала
            if(currentRelays[i].enabled) {
                
                // 1. Авто-Включение (Независимо)
                if(currentRelays[i].scenario.autoOn && currentRelays[i].scenario.sensorOnIdx != -1) {
                    int sIdx = currentRelays[i].scenario.sensorOnIdx;
                    if(sIdx >= 0 && sIdx < MAX_SENSORS && currentSensors[sIdx].enabled && currentTemps[sIdx] != -999.0) {
                        if(currentTemps[sIdx] < currentRelays[i].scenario.tempOn) {
                            if(!currentRelays[i].state) {
                                currentRelays[i].state = true;
                                digitalWrite(PIN_RELAY_1, HIGH);
                                storage.saveConfig(currentSensors, currentRelays);
                            }
                        }
                    }
                }

                // 2. Авто-Выключение (Независимо)
                if(currentRelays[i].scenario.autoOff && currentRelays[i].scenario.sensorOffIdx != -1) {
                    int sIdx = currentRelays[i].scenario.sensorOffIdx;
                    if(sIdx >= 0 && sIdx < MAX_SENSORS && currentSensors[sIdx].enabled && currentTemps[sIdx] != -999.0) {
                        if(currentTemps[sIdx] > currentRelays[i].scenario.tempOff) {
                            if(currentRelays[i].state) {
                                currentRelays[i].state = false;
                                digitalWrite(PIN_RELAY_1, LOW);
                                storage.saveConfig(currentSensors, currentRelays);
                            }
                        }
                    }
                }
            }
        }

        lastTempRead = millis();
    }
}
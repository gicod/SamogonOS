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
float currentTemps[MAX_SENSORS];
RelayConfig currentRelays[MAX_RELAYS];
int relayCount = 0;

String system_status_msg = "SamogonOS Ready";

void setup() {
    Serial.begin(115200);
    storage.init();
    
    // Загрузка сохраненных конфигураций
    storage.loadSensors(currentSensors, sensorCount);
    storage.loadRelays(currentRelays, relayCount);
    
    // Инициализация пинов для сохраненных реле
    for(int i=0; i<relayCount; i++) {
        pinMode(currentRelays[i].pin, OUTPUT);
    }
    
    sensors.begin();
    wifiMgr.init();
    setupWebServer();
}

void loop() {
    wifiMgr.process();
    server.handleClient();

    static unsigned long lastTempRead = 0;
    // Чтение температур только для активных датчиков каждые 2 секунды
    if (millis() - lastTempRead > 2000) {
        sensors.requestTemperatures();
        
        // Массив для хранения текущих показаний всех датчиков
        float currentTemps[MAX_SENSORS];
        
        for(int i = 0; i < sensorCount; i++) {
            currentTemps[i] = sensors.getTempC(currentSensors[i].address);
            
            // Проверка на ошибку чтения (-127°C означает сбой шины или отсутствие датчика)
            if (currentTemps[i] == DEVICE_DISCONNECTED_C) {
                currentTemps[i] = -999.0; 
            }
        }
        
        // Здесь можно обновить глобальные переменные для веб-интерфейса
        // Например, если у вас есть глобальный массив temps[]:
        // memcpy(temps, currentTemps, sizeof(float) * sensorCount);
        
        lastTempRead = millis();
    }
}
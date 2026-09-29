#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ESP8266WebServer.h>
#include "config.h"
#include "wifi_manager.h"
#include "web_interface.h"

// Глобальные объекты (теперь доступны во всех .h файлах через extern)
SmartWiFiManager wifiMgr;
ESP8266WebServer server(80);
OneWire oneWire(PIN_ONE_WIRE);
DallasTemperature sensors(&oneWire);

float temp_black = 0, temp_yellow = 0, temp_green = 0, temp_red = 0;
bool relay_states[4] = {false, false, false, false};
String system_status_msg = "SamogonOS Ready";

unsigned long lastTempRead = 0;
unsigned long lastButtonCheck = 0;
unsigned long buzzerStartTime = 0;
bool buzzerActive = false;

void playBuzzer(unsigned long duration_ms) {
    if (!buzzerActive) {
        digitalWrite(PIN_BUZZER, HIGH);
        buzzerStartTime = millis();
        buzzerActive = true;
    }
    if (millis() - buzzerStartTime >= duration_ms) {
        digitalWrite(PIN_BUZZER, LOW);
        buzzerActive = false;
    }
}

void updateStatus(const String& msg) {
    system_status_msg = msg;
}

void setup() {
    Serial.begin(115200);
    
    pinMode(PIN_RELAY_1, OUTPUT);
    pinMode(PIN_RELAY_2, OUTPUT);
    pinMode(PIN_RELAY_3, OUTPUT);
    pinMode(PIN_RELAY_4, OUTPUT);
    pinMode(PIN_BUZZER, OUTPUT);
    pinMode(PIN_BUTTON_1, INPUT);
    pinMode(PIN_BUTTON_2, INPUT);
    pinMode(PIN_BUTTON_3, INPUT);

    sensors.begin();
    wifiMgr.init();
    setupWebServer(); // Больше не передаем server по ссылке
    updateStatus("Система готова");
}

void loop() {
    wifiMgr.process();
    server.handleClient();

    unsigned long now = millis();

    // Неблокирующее управление зуммером
    if (buzzerActive && millis() - buzzerStartTime > 5000) { 
        digitalWrite(PIN_BUZZER, LOW); 
        buzzerActive = false; 
    }

    // Чтение температур и автоматика каждые 2 секунды
    if (now - lastTempRead > 2000) {
        sensors.requestTemperatures();
        temp_black = sensors.getTempC(ADDR_SENSOR_BLACK);
        temp_yellow = sensors.getTempC(ADDR_SENSOR_YELLOW);
        temp_green = sensors.getTempC(ADDR_SENSOR_GREEN);
        temp_red = sensors.getTempC(ADDR_SENSOR_RED);
        
        // Автоматика охлаждения
        if (temp_green > TEMP_COOLING_ON) {
            digitalWrite(PIN_RELAY_3, HIGH);
            updateStatus("Охлаждение активно");
        }
        
        // Автоматика воды
        if (temp_red > TEMP_WATER_CRIT) {
            digitalWrite(PIN_RELAY_1, HIGH);
            updateStatus("КРИТИЧЕСКИ: НЕТ ВОДЫ!");
            playBuzzer(5000);
        } else if (temp_red > TEMP_WATER_WARN) {
            updateStatus("Внимание: Высокая темп. воды");
            playBuzzer(1000);
        } else if (temp_red > TEMP_WATER_ADD_ON) {
            digitalWrite(PIN_RELAY_4, HIGH);
            updateStatus("Доп. подача воды");
        } else {
            digitalWrite(PIN_RELAY_4, LOW);
            if (system_status_msg == "Доп. подача воды") updateStatus("Норма");
        }

        // Защита от захлеба
        if (temp_black > TEMP_COLUMN_FLOOD) {
            digitalWrite(PIN_RELAY_1, HIGH);
            updateStatus("АВАРИЯ: Захлеб колонны!");
            playBuzzer(5000);
        } else if (temp_black > TEMP_COLUMN_WARN_MIN && temp_black < TEMP_COLUMN_WARN_MAX) {
            updateStatus("Внимание: Слишком много мощности");
            playBuzzer(3000);
        }

        // Выход на режим
        if (temp_green > TEMP_COOLING_ON && temp_green < 65.0f) {
            updateStatus("Выход на режим");
            playBuzzer(300);
        }

        lastTempRead = now;
    }

    // Опрос кнопок каждые 200мс
    if (now - lastButtonCheck > 200) {
        if (digitalRead(PIN_BUTTON_1)) { relay_states[0] = !relay_states[0]; digitalWrite(PIN_RELAY_1, relay_states[0]); }
        if (digitalRead(PIN_BUTTON_2)) { relay_states[1] = !relay_states[1]; digitalWrite(PIN_RELAY_2, relay_states[1]); }
        if (digitalRead(PIN_BUTTON_3)) { relay_states[2] = !relay_states[2]; digitalWrite(PIN_RELAY_3, relay_states[2]); }
        lastButtonCheck = now;
    }
}
#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// --- Системные константы ---
#define MAX_SENSORS 10      // ИЗМЕНЕНО: Максимум 10 датчиков температуры
#define MAX_RELAYS 4        // Лимит реле остался прежним
#define PIN_ONE_WIRE D4
#define PIN_BUZZER   D8
#define AP_SSID      "SamogonOS-Setup"
#define AP_PASSWORD  ""

// --- Доступные пины для реле ---
const int AVAILABLE_RELAY_PINS[] = {D3, D5, D6, D7};
const char* AVAILABLE_RELAY_PIN_NAMES[] = {"D3", "D5", "D6", "D7"};

// --- Структуры конфигурации ---
struct SensorConfig {
    byte address[8];
    char name[20];
    bool active;
};

struct RelayConfig {
    int pin;
    char name[20];
    bool active;
    bool state;
};

#endif
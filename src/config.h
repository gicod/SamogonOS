#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// --- Фиксированные лимиты ---
#define MAX_SENSORS 6
#define MAX_RELAYS 4

// --- Пины системы ---
#define PIN_ONE_WIRE D4
#define PIN_BUZZER   D8
#define AP_SSID      "SamogonOS-Setup"
#define AP_PASSWORD  ""

// --- Доступные пины для реле (фиксированные) ---
const int AVAILABLE_RELAY_PINS[] = {D3, D5, D6, D7};

// --- Имена по умолчанию (хранятся в Flash, не в RAM/EEPROM) ---
const char* DEFAULT_SENSOR_NAMES[] = {"Датчик 1", "Датчик 2", "Датчик 3", "Датчик 4", "Датчик 5", "Датчик 6"};
const char* DEFAULT_RELAY_NAMES[] = {"Реле 1", "Реле 2", "Реле 3", "Реле 4"};

// --- Структуры конфигурации ---
struct SensorConfig {
    byte address[8];
    bool enabled; 
    // Имя больше не храним в структуре, берем из DEFAULT_SENSOR_NAMES[i]
};

struct RelayConfig {
    int pin;      // Берется из AVAILABLE_RELAY_PINS[i] при инициализации
    bool enabled; 
    bool state;   // Текущее состояние (ВКЛ/ВЫКЛ) - можно тоже не сохранять, если не нужно помнить после перезагрузки
};

#endif
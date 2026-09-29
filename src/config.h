#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// --- Лимиты ---
#define MAX_SENSORS 6
#define MAX_RELAYS 1 // Оставлено всего одно реле

// --- НОВАЯ РАСПИНОВКА ---
#define PIN_ONE_WIRE D2 // Шина датчиков перенесена на D2
#define PIN_BUZZER   D7 // Зуммер перенесен на D7
#define PIN_RELAY_1  D1 // Реле перенесено на D1

// --- Wi-Fi ---
#define AP_SSID      "SamogonOS-Setup"
#define AP_PASSWORD  ""

// --- Имена по умолчанию ---
const char* DEFAULT_SENSOR_NAMES[] = {"Датчик 1", "Датчик 2", "Датчик 3", "Датчик 4", "Датчик 5", "Датчик 6"};
const char* DEFAULT_RELAY_NAMES[] = {"Реле 1"}; // Только одно имя

// --- Структуры ---
struct SensorConfig {
    byte address[8];
    bool enabled; 
};

struct RelayConfig {
    int pin;      
    bool enabled; 
    bool state;   
};

#endif
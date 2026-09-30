#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// --- Лимиты ---
#define MAX_SENSORS 6
#define MAX_RELAYS 1 // У нас одно реле

// --- Пины ---
#define PIN_ONE_WIRE D2
#define PIN_BUZZER   D7
#define PIN_RELAY_1  D1

// --- Wi-Fi ---
#define AP_SSID      "SamogonOS-Setup"
#define AP_PASSWORD  ""

// --- Имена ---
const char* DEFAULT_SENSOR_NAMES[] = {"Датчик 1", "Датчик 2", "Датчик 3", "Датчик 4", "Датчик 5", "Датчик 6"};
const char* DEFAULT_RELAY_NAMES[] = {"Реле 1"};

// --- Структуры ---
struct SensorConfig {
    byte address[8];
    bool enabled; 
};

struct RelayConfig {
    int pin;      
    bool enabled; // Включено ли реле вообще (питание)
    bool state;   // Текущее состояние пина (HIGH/LOW)
    
    // --- НОВАЯ ЛОГИКА СЦЕНАРИЯ ---
    struct Scenario {
        bool autoOn;       // Тумблер Авто-ВКЛ
        int sensorOnIdx;   // Датчик для ВКЛ
        float tempOn;      // Порог ВКЛ
        
        bool autoOff;      // Тумблер Авто-ВЫКЛ
        int sensorOffIdx;  // Датчик для ВЫКЛ
        float tempOff;     // Порог ВЫКЛ
    } scenario;
};

#endif
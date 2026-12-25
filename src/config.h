#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// --- Лимиты ---
#define PHYSICAL_SENSOR_COUNT 5
#define TEST_SENSOR_INDEX PHYSICAL_SENSOR_COUNT
#define MAX_SENSORS (PHYSICAL_SENSOR_COUNT + 1)
#define MAX_RELAYS 1 // У нас одно реле
#define BUZZER_SCENARIO_COUNT 3

// --- Пины ---
#define PIN_ONE_WIRE D2
#define PIN_BUZZER   D7
#define PIN_RELAY_1  D1
#define PIN_PUMP     D0
#define PUMP_CYCLE_MS 3000
#define HEATER_PWM_PERIOD_MS 1000

// --- Wi-Fi ---
#define AP_SSID      "SamogonOS-Setup"
#define AP_PASSWORD  ""
#define OTA_LOGIN    "admin"
#define OTA_PASS     "samogon"

// --- Имена ---
const char* DEFAULT_SENSOR_NAMES[] = {"🌡️ Куб", "🌡️ Царга", "🌡️ Отбор", "🌡️ ТСА", "🌡️ Слив", "🌡️ Тест"};
const char* SENSOR_SELECTION_NAMES[] = {"Куб", "Царга", "Отбор", "ТСА", "Слив", "Тест"};
const char* DEFAULT_RELAY_NAMES[] = {"Нагреватель"};
const char* DEFAULT_PUMP_NAME = "Кран";
const char* BUZZER_SCENARIO_NAMES[] = {
    "🚨 1",
    "🚨 2",
    "🚨 3"
};

// --- Отладочная информация для экрана Debug ---
const char* DEBUG_INFO[] = {
    "Пин датчиков: D2 (OneWire)",
    "Пин реле: D1, активный HIGH",
    "Пин крана: D0, активный HIGH",
    "Пин динамика: D7, активный HIGH",
    "OTA Логин: admin",
    "OTA Пароль: samogon"
};
const int DEBUG_INFO_COUNT = sizeof(DEBUG_INFO) / sizeof(DEBUG_INFO[0]);

// --- Структуры ---
struct SensorConfig {
    byte address[8];
    bool enabled; 
    bool simulated;
    float simulatedTemperature;
};

struct RelayConfig {
    int pin;      
    bool enabled; // Включено ли реле вообще (питание)
    bool state;   // Текущее состояние пина (HIGH/LOW)
    uint8_t powerPercent;
    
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

struct PumpConfig {
    bool enabled;
    uint8_t dutyPercent;
    bool state;
};

struct BuzzerScenarioConfig {
    bool enabled;
    int sensorIndex;
    float threshold;
};

struct BuzzerConfig {
    BuzzerScenarioConfig scenarios[BUZZER_SCENARIO_COUNT];
};

#endif
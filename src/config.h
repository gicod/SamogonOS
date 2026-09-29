#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// --- Пины NodeMCU (Без LCD) ---
#define PIN_RELAY_1       D3  // Питание / Аварийное отключение
#define PIN_RELAY_2       D5  // Реле 2
#define PIN_RELAY_3       D6  // Охлаждение
#define PIN_RELAY_4       D7  // Доп. вода
#define PIN_BUTTON_1      D0  // Кнопка Реле 1
#define PIN_BUTTON_2      D1  // Кнопка Реле 2
#define PIN_BUTTON_3      D2  // Кнопка Реле 3
#define PIN_BUZZER        D8  // Зуммер
#define PIN_ONE_WIRE      D4  // Шина DS18B20

// --- Адреса датчиков DS18B20 (из оригинального кода) ---
const byte ADDR_SENSOR_BLACK[] PROGMEM = { 0x28, 0x11, 0x17, 0x48, 0xF6, 0x35, 0x3C, 0x30 };
const byte ADDR_SENSOR_YELLOW[] PROGMEM = { 0x28, 0xA4, 0x10, 0x48, 0xF6, 0x0F, 0x3C, 0x47 };
const byte ADDR_SENSOR_GREEN[] PROGMEM = { 0x28, 0xDB, 0x97, 0x48, 0xF6, 0xA5, 0x3C, 0x68 };
const byte ADDR_SENSOR_RED[] PROGMEM = { 0x28, 0xD7, 0x47, 0x48, 0xF6, 0x9E, 0x3C, 0x45 };

// --- Пороги температур (восстановлены из логики getSendData) ---
#define TEMP_COOLING_ON     60.0f
#define TEMP_WATER_ADD_ON   40.0f
#define TEMP_WATER_WARN     45.0f
#define TEMP_WATER_CRIT     60.0f
#define TEMP_COLUMN_FLOOD   65.0f
#define TEMP_COLUMN_WARN_MIN 45.0f
#define TEMP_COLUMN_WARN_MAX 55.0f
#define TEMP_MODE_READY_MIN 60.0f
#define TEMP_MODE_READY_MAX 65.0f

// --- Настройки AP режима ---
#define AP_SSID             "SamogonOS"
#define AP_PASSWORD         "" 

#endif
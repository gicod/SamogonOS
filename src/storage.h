#ifndef STORAGE_H
#define STORAGE_H

#include <EEPROM.h>
#include <ArduinoJson.h>
#include "config.h"

// Увеличиваем буфер для 10 датчиков + запас
static StaticJsonDocument<2048> jsonDoc; 

class ConfigStorage {
private:
    const int EEPROM_SIZE = 2048; // Увеличили размер EEPROM
public:
    void init() {
        EEPROM.begin(EEPROM_SIZE);
    }

    bool loadSensors(SensorConfig sensors[], int &count) {
        // Читаем EEPROM напрямую в char-буфер, избегая String
        char jsonBuffer[EEPROM_SIZE];
        int len = 0;
        for(int i=0; i<EEPROM_SIZE; i++) {
            char c = EEPROM.read(i);
            if(c == '\0' || c == 255) break; // 255 - пустая ячейка флеш-памяти
            jsonBuffer[len++] = c;
        }
        jsonBuffer[len] = '\0';

        if(len == 0) return false;

        DeserializationError error = deserializeJson(jsonDoc, jsonBuffer);
        if(error) {
            Serial.print("[Storage] JSON parse error: ");
            Serial.println(error.c_str());
            return false;
        }
        
        count = 0;
        JsonArray arr = jsonDoc["sensors"].as<JsonArray>();
        for(JsonVariant s : arr) {
            if(count >= MAX_SENSORS) break;
            String addr = s["addr"].as<String>();
            for(int b=0; b<8; b++) {
                sensors[count].address[b] = strtoul(addr.substring(b*2, b*2+2).c_str(), NULL, 16);
            }
            strncpy(sensors[count].name, s["name"].as<const char*>(), 19);
            sensors[count].active = true;
            count++;
        }
        return count > 0;
    }

    void saveSensors(SensorConfig sensors[], int count) {
        jsonDoc.clear();
        JsonArray arr = jsonDoc["sensors"].to<JsonArray>();
        
        for(int i=0; i<count; i++) {
            JsonObject obj = arr.add();
            String addr = "";
            for(int b=0; b<8; b++) {
                char buf[3]; sprintf(buf, "%02X", sensors[i].address[b]);
                addr += buf;
            }
            obj["addr"] = addr;
            obj["name"] = sensors[i].name;
        }
        
        // Сериализуем сразу в EEPROM, минуя промежуточный String
        size_t len = serializeJson(jsonDoc, (char*)nullptr, 0); // Узнаем размер
        if(len >= EEPROM_SIZE) {
            Serial.println("[Storage] Error: Data too large for EEPROM!");
            return;
        }

        char jsonBuffer[EEPROM_SIZE];
        serializeJson(jsonDoc, jsonBuffer, EEPROM_SIZE);
        
        for(size_t i=0; i<len; i++) {
            EEPROM.write(i, jsonBuffer[i]);
        }
        EEPROM.write(len, '\0'); // Нуль-терминатор
        EEPROM.commit();
        Serial.println("[Storage] Sensors saved successfully");
    }

    // Аналогичные методы для реле (loadRelays/saveRelays) нужно обновить по такому же принципу
    bool loadRelays(RelayConfig relays[], int &count) {
        char jsonBuffer[EEPROM_SIZE];
        int len = 0;
        // Для простоты примера опускаю полную реализацию, логика идентична loadSensors
        // В реальном коде лучше хранить датчики и реле в разных секторах EEPROM или одном JSON
        return false; 
    }
    
    void saveRelays(RelayConfig relays[], int count) {
        // Аналогично saveSensors
    }
};

#endif
#ifndef STORAGE_H
#define STORAGE_H

#include <EEPROM.h>
// Используем StaticJsonDocument вместо JsonDocument для совместимости с ArduinoJson v6
#include <ArduinoJson.h> 
#include "config.h"

// Размер буфера подобран под хранение ~8 датчиков и 4 реле
static StaticJsonDocument<1024> jsonDoc; 

class ConfigStorage {
private:
    const int EEPROM_SIZE = 1024;
public:
    void init() {
        EEPROM.begin(EEPROM_SIZE);
    }

    bool loadSensors(SensorConfig sensors[], int &count) {
        String json = "";
        for(int i=0; i<EEPROM_SIZE; i++) {
            char c = EEPROM.read(i);
            if(c == '\0') break;
            json += c;
        }
        
        if(json.length() == 0) return false;
        
        DeserializationError error = deserializeJson(jsonDoc, json);
        if(error) return false;
        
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
        
        String json;
        serializeJson(jsonDoc, json);
        
        for(size_t i=0; i < json.length() && i < (size_t)EEPROM_SIZE; i++) {
            EEPROM.write(i, json[i]);
        }
        if(json.length() < (size_t)EEPROM_SIZE) {
            EEPROM.write(json.length(), '\0');
        }
        EEPROM.commit();
    }

    bool loadRelays(RelayConfig relays[], int &count) {
        // Логика загрузки реле аналогична датчикам
        // Для краткости опущена, но использует тот же jsonDoc
        return false; 
    }
    
    void saveRelays(RelayConfig relays[], int count) {
        // Логика сохранения реле аналогична датчикам
    }
};

#endif
#ifndef STORAGE_H
#define STORAGE_H

#include <EEPROM.h>
#include <ArduinoJson.h>
#include "config.h"

// 512 байт более чем достаточно для 6 датчиков и 1 реле
static StaticJsonDocument<512> jsonDoc; 

class ConfigStorage {
private:
    const size_t EEPROM_SIZE = 512; 
public:
    void init() {
        EEPROM.begin(EEPROM_SIZE);
    }

    bool loadSensors(SensorConfig sensors[]) {
        char jsonBuffer[512];
        size_t len = 0;
        for(size_t i = 0; i < EEPROM_SIZE; i++) {
            char c = EEPROM.read(i);
            if(c == '\0' || c == (char)0xFF) break;
            if(len < sizeof(jsonBuffer) - 1) jsonBuffer[len++] = c;
        }
        jsonBuffer[len] = '\0';
        if(len == 0) return false;

        DeserializationError error = deserializeJson(jsonDoc, jsonBuffer);
        if(error) return false;
        
        int i = 0;
        JsonArray arr = jsonDoc["s"].as<JsonArray>();
        for(JsonVariant s : arr) {
            if(i >= MAX_SENSORS) break;
            String addr = s["a"].as<String>();
            for(int b=0; b<8; b++) {
                sensors[i].address[b] = strtoul(addr.substring(b*2, b*2+2).c_str(), NULL, 16);
            }
            sensors[i].enabled = s["e"].as<bool>();
            i++;
        }
        return true;
    }

    void saveSensors(SensorConfig sensors[]) {
        jsonDoc.clear();
        JsonArray arr = jsonDoc["s"].to<JsonArray>();
        
        for(int i=0; i<MAX_SENSORS; i++) {
            JsonObject obj = arr.add();
            String addr = "";
            for(int b=0; b<8; b++) {
                char buf[3]; sprintf(buf, "%02X", sensors[i].address[b]);
                addr += buf;
            }
            obj["a"] = addr;
            obj["e"] = sensors[i].enabled;
        }
        
        char jsonBuffer[512];
        size_t len = serializeJson(jsonDoc, jsonBuffer, sizeof(jsonBuffer));
        if(len >= EEPROM_SIZE) return;

        for(size_t i=0; i<len; i++) EEPROM.write(i, jsonBuffer[i]);
        EEPROM.write(len, '\0');
        EEPROM.commit();
    }

    bool loadRelays(RelayConfig relays[]) {
        char jsonBuffer[512];
        size_t len = 0;
        for(size_t i = 0; i < EEPROM_SIZE; i++) {
            char c = EEPROM.read(i);
            if(c == '\0' || c == (char)0xFF) break;
            if(len < sizeof(jsonBuffer) - 1) jsonBuffer[len++] = c;
        }
        jsonBuffer[len] = '\0';
        if(len == 0) return false;

        StaticJsonDocument<512> tempDoc;
        if(deserializeJson(tempDoc, jsonBuffer)) return false;

        int i = 0;
        JsonArray arr = tempDoc["r"].as<JsonArray>();
        for(JsonVariant r : arr) {
            if(i >= MAX_RELAYS) break;
            relays[i].enabled = r["e"].as<bool>();
            relays[i].state = r["st"].as<bool>(); // Сохраняем и состояние
            i++;
        }
        return true;
    }
    
    void saveRelays(RelayConfig relays[]) {
        char jsonBuffer[512];
        size_t len = 0;
        for(size_t i = 0; i < EEPROM_SIZE; i++) {
            char c = EEPROM.read(i);
            if(c == '\0' || c == (char)0xFF) break;
            if(len < sizeof(jsonBuffer) - 1) jsonBuffer[len++] = c;
        }
        jsonBuffer[len] = '\0';

        StaticJsonDocument<512> fullDoc;
        if(len > 0) deserializeJson(fullDoc, jsonBuffer);

        JsonArray arr = fullDoc["r"].to<JsonArray>();
        for(int i=0; i<MAX_RELAYS; i++) {
            JsonObject obj = arr.add();
            obj["e"] = relays[i].enabled;
            obj["st"] = relays[i].state;
        }

        size_t newLen = serializeJson(fullDoc, jsonBuffer, sizeof(jsonBuffer));
        if(newLen >= EEPROM_SIZE) return;

        for(size_t i=0; i<newLen; i++) EEPROM.write(i, jsonBuffer[i]);
        EEPROM.write(newLen, '\0');
        EEPROM.commit();
    }
};

#endif
#ifndef STORAGE_H
#define STORAGE_H

#include <LittleFS.h>
#include <ArduinoJson.h>
#include "config.h"

// Буфер для JSON. 1024 байт достаточно для наших настроек.
// Используем глобальный документ, чтобы не создавать его в стеке каждый раз.
StaticJsonDocument<1024> jsonDoc; 

class ConfigStorage {
private:
    const char* filename = "/config.json";

public:
    void init() {
        if (!LittleFS.begin()) {
            Serial.println("[Storage] LittleFS Mount Failed! Formatting...");
            LittleFS.format(); // Форматируем если ошибка (первый запуск)
            if (!LittleFS.begin()) {
                Serial.println("[Storage] LittleFS Format Failed!");
                return;
            }
        }
        Serial.println("[Storage] LittleFS Mounted Successfully");
    }

    bool loadConfig(SensorConfig sensors[], RelayConfig relays[]) {
        if (!LittleFS.exists(filename)) {
            Serial.println("[Storage] Config file not found. Using defaults.");
            return false;
        }

        File file = LittleFS.open(filename, "r");
        if (!file) {
            Serial.println("[Storage] Failed to open file for reading");
            return false;
        }

        // Десериализация напрямую из файла
        DeserializationError error = deserializeJson(jsonDoc, file);
        file.close();

        if (error) {
            Serial.print("[Storage] JSON parse error: ");
            Serial.println(error.c_str());
            return false;
        }

        // --- Чтение Датчиков ---
        JsonArray sArr = jsonDoc["sensors"];
        int sCount = 0;
        for (JsonObject obj : sArr) {
            if (sCount >= MAX_SENSORS) break;
            
            String addr = obj["a"].as<String>();
            // Парсим адрес из строки "2811..." в байты
            if (addr.length() == 16) {
                for(int b=0; b<8; b++) {
                    sensors[sCount].address[b] = strtoul(addr.substring(b*2, b*2+2).c_str(), NULL, 16);
                }
            } else {
                // Если адрес битый, обнуляем
                for(int b=0; b<8; b++) sensors[sCount].address[b] = 0;
            }
            
            sensors[sCount].enabled = obj["e"].as<bool>();
            sCount++;
        }

        // --- Чтение Реле ---
        JsonArray rArr = jsonDoc["relays"];
        int rCount = 0;
        for (JsonObject obj : rArr) {
            if (rCount >= MAX_RELAYS) break;
            relays[rCount].enabled = obj["e"].as<bool>();
            relays[rCount].state = obj["st"].as<bool>();
            rCount++;
        }

        Serial.println("[Storage] Config loaded from " + String(filename));
        return true;
    }

    void saveConfig(SensorConfig sensors[], RelayConfig relays[]) {
        jsonDoc.clear();

        // --- Сохранение Датчиков ---
        JsonArray sArr = jsonDoc.createNestedArray("sensors");
        for(int i=0; i<MAX_SENSORS; i++) {
            JsonObject obj = sArr.createNestedObject();
            
            // Конвертируем байты адреса в строку
            String addr = "";
            for(int b=0; b<8; b++) {
                char buf[3]; sprintf(buf, "%02X", sensors[i].address[b]);
                addr += buf;
            }
            
            obj["a"] = addr;
            obj["e"] = sensors[i].enabled;
        }

        // --- Сохранение Реле ---
        JsonArray rArr = jsonDoc.createNestedArray("relays");
        for(int i=0; i<MAX_RELAYS; i++) {
            JsonObject obj = rArr.createNestedObject();
            obj["e"] = relays[i].enabled;
            obj["st"] = relays[i].state;
        }

        File file = LittleFS.open(filename, "w");
        if (!file) {
            Serial.println("[Storage] Failed to open file for writing");
            return;
        }

        if (serializeJson(jsonDoc, file) == 0) {
            Serial.println("[Storage] Failed to write to file");
        } else {
            Serial.println("[Storage] Config saved to " + String(filename));
        }
        file.close();
    }

    // Для экрана DEV: получить содержимое файла
    String getRawContent() {
        if (!LittleFS.exists(filename)) return "File not found";
        File file = LittleFS.open(filename, "r");
        String content = file.readString();
        file.close();
        return content;
    }

    // Для кнопки "Стереть": удалить файл
    void clearConfig() {
        if (LittleFS.exists(filename)) {
            LittleFS.remove(filename);
            Serial.println("[Storage] Config file deleted");
        }
    }
};

#endif
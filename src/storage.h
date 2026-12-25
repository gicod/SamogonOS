#ifndef STORAGE_H
#define STORAGE_H

#include <LittleFS.h>
#include <ArduinoJson.h>
#include "config.h"

// Буфер для конфигурации датчиков, реле, крана и динамика.
// Используем глобальный документ, чтобы не создавать его в стеке каждый раз.
StaticJsonDocument<2048> jsonDoc; 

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

    bool loadConfig(SensorConfig sensors[], RelayConfig relays[], PumpConfig &pump, BuzzerConfig &buzzer) {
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
            sensors[sCount].simulated = obj["sim"] | sensors[sCount].simulated;
            if (sensors[sCount].simulated) {
                float temperature = obj["t"] | sensors[sCount].simulatedTemperature;
                sensors[sCount].simulatedTemperature = constrain(temperature, -55.0f, 125.0f);
            }
            sCount++;
        }

        // --- Чтение Реле ---
        JsonArray rArr = jsonDoc["relays"];
        int rCount = 0;
        for (JsonObject obj : rArr) {
            if (rCount >= MAX_RELAYS) break;
            relays[rCount].enabled = obj["e"].as<bool>();
            relays[rCount].state = obj["st"].as<bool>();
            int powerPercent = obj["pct"] | relays[rCount].powerPercent;
            relays[rCount].powerPercent = static_cast<uint8_t>(
                constrain(powerPercent, 0, 100));
            
            // Читаем сценарий
            if (obj.containsKey("sc")) {
                JsonObject sc = obj["sc"];
                relays[rCount].scenario.autoOn = sc["aon"].as<bool>();
                relays[rCount].scenario.sensorOnIdx = sc["son"].as<int>();
                relays[rCount].scenario.tempOn = sc["ton"].as<float>();
                relays[rCount].scenario.autoOff = sc["aof"].as<bool>();
                relays[rCount].scenario.sensorOffIdx = sc["sof"].as<int>();
                relays[rCount].scenario.tempOff = sc["tof"].as<float>();
            } else {
                // Значения по умолчанию, если файла нет или старый формат
                relays[rCount].scenario.autoOn = false;
                relays[rCount].scenario.sensorOnIdx = -1;
                relays[rCount].scenario.tempOn = 0;
                relays[rCount].scenario.autoOff = false;
                relays[rCount].scenario.sensorOffIdx = -1;
                relays[rCount].scenario.tempOff = 0;
            }
            rCount++;
        }

        JsonObject pumpObj = jsonDoc["pump"];
        if (!pumpObj.isNull()) {
            pump.enabled = pumpObj["e"] | false;
            int dutyPercent = pumpObj["pct"] | pump.dutyPercent;
            pump.dutyPercent = static_cast<uint8_t>(constrain(dutyPercent, 0, 100));
        }

        JsonArray buzzerScenarios = jsonDoc["buzzer"]["scenarios"];
        int buzzerCount = 0;
        for (JsonObject obj : buzzerScenarios) {
            if (buzzerCount >= BUZZER_SCENARIO_COUNT) break;
            buzzer.scenarios[buzzerCount].enabled = obj["e"] | false;
            int sensorIndex = obj["s"] | -1;
            buzzer.scenarios[buzzerCount].sensorIndex =
                (sensorIndex >= 0 && sensorIndex < MAX_SENSORS) ? sensorIndex : -1;
            buzzer.scenarios[buzzerCount].threshold = obj["t"] | 0.0f;
            buzzerCount++;
        }

        Serial.println("[Storage] Config loaded from " + String(filename));
        return true;
    }

    void saveConfig(SensorConfig sensors[], RelayConfig relays[], const PumpConfig &pump, const BuzzerConfig &buzzer) {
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
            obj["sim"] = sensors[i].simulated;
            if (sensors[i].simulated) {
                obj["t"] = sensors[i].simulatedTemperature;
            }
        }

        // --- Сохранение Реле ---
        JsonArray rArr = jsonDoc.createNestedArray("relays");
        for(int i=0; i<MAX_RELAYS; i++) {
            JsonObject obj = rArr.createNestedObject();
            obj["e"] = relays[i].enabled;
            obj["st"] = relays[i].state;
            obj["pct"] = relays[i].powerPercent;
            
            // Сохраняем сценарий
            JsonObject sc = obj.createNestedObject("sc");
            sc["aon"] = relays[i].scenario.autoOn;
            sc["son"] = relays[i].scenario.sensorOnIdx;
            sc["ton"] = relays[i].scenario.tempOn;
            sc["aof"] = relays[i].scenario.autoOff;
            sc["sof"] = relays[i].scenario.sensorOffIdx;
            sc["tof"] = relays[i].scenario.tempOff;
        }

        JsonObject pumpObj = jsonDoc.createNestedObject("pump");
        pumpObj["e"] = pump.enabled;
        pumpObj["pct"] = pump.dutyPercent;

        JsonObject buzzerObj = jsonDoc.createNestedObject("buzzer");
        JsonArray buzzerScenarios = buzzerObj.createNestedArray("scenarios");
        for (int i = 0; i < BUZZER_SCENARIO_COUNT; i++) {
            JsonObject obj = buzzerScenarios.createNestedObject();
            obj["e"] = buzzer.scenarios[i].enabled;
            obj["s"] = buzzer.scenarios[i].sensorIndex;
            obj["t"] = buzzer.scenarios[i].threshold;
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
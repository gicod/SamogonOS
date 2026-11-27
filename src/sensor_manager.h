#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include <Arduino.h>
#include <DallasTemperature.h>
#include "config.h"

class SensorManager {
private:
    DallasTemperature &sensors;
    SensorConfig (&configs)[MAX_SENSORS];
    float (&temperatures)[MAX_SENSORS];
    unsigned long lastUpdate = 0;

public:
    SensorManager(DallasTemperature &sensorBus,
                  SensorConfig (&sensorConfigs)[MAX_SENSORS],
                  float (&currentTemperatures)[MAX_SENSORS])
        : sensors(sensorBus),
          configs(sensorConfigs),
          temperatures(currentTemperatures) {}

    void begin() {
        sensors.begin();
        for (int i = 0; i < MAX_SENSORS; i++) {
            temperatures[i] = -999.0;
        }
    }

    bool update() {
        unsigned long now = millis();
        if (now - lastUpdate < 1000) {
            return false;
        }
        lastUpdate = now;

        sensors.requestTemperatures();
        for (int i = 0; i < MAX_SENSORS; i++) {
            if (configs[i].enabled) {
                float temperature = sensors.getTempC(configs[i].address);
                temperatures[i] = (temperature == DEVICE_DISCONNECTED_C)
                    ? -999.0
                    : temperature;
            } else {
                temperatures[i] = -999.0;
            }
        }
        return true;
    }

    bool setAddress(int index, const String &address) {
        if (index < 0 || index >= MAX_SENSORS) {
            return false;
        }

        if (address.length() != 16) {
            reset(index);
            return true;
        }

        for (int byteIndex = 0; byteIndex < 8; byteIndex++) {
            configs[index].address[byteIndex] = strtoul(
                address.substring(byteIndex * 2, byteIndex * 2 + 2).c_str(),
                NULL,
                16);
        }
        return true;
    }

    void setEnabled(int index, bool enabled) {
        if (index >= 0 && index < MAX_SENSORS) {
            configs[index].enabled = enabled;
        }
    }

    void reset(int index) {
        if (index < 0 || index >= MAX_SENSORS) {
            return;
        }

        configs[index].enabled = false;
        temperatures[index] = -999.0;
        for (int byteIndex = 0; byteIndex < 8; byteIndex++) {
            configs[index].address[byteIndex] = 0;
        }
    }

    String addressToString(int index) const {
        if (index < 0 || index >= MAX_SENSORS) {
            return "";
        }

        String address;
        for (int byteIndex = 0; byteIndex < 8; byteIndex++) {
            char buffer[3];
            snprintf(buffer, sizeof(buffer), "%02X", configs[index].address[byteIndex]);
            address += buffer;
        }
        return address;
    }

    String buildScanJson() {
        String json = "[";
        DeviceAddress address;
        int count = 0;

        while (sensors.getAddress(address, count)) {
            if (count >= MAX_SENSORS) {
                break;
            }
            if (count > 0) {
                json += ",";
            }

            json += "\"";
            for (int byteIndex = 0; byteIndex < 8; byteIndex++) {
                char buffer[3];
                snprintf(buffer, sizeof(buffer), "%02X", address[byteIndex]);
                json += buffer;
            }
            json += "\"";
            count++;
        }

        json += "]";
        return json;
    }
};

#endif

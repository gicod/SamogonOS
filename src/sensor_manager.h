#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include <Arduino.h>
#include <DallasTemperature.h>
#include "config.h"

class SensorManager {
private:
    enum {
        POLL_INTERVAL_MS = 1000,
        SENSOR_STAGGER_MS = 150
    };

    DallasTemperature &sensors;
    SensorConfig (&configs)[MAX_SENSORS];
    float (&temperatures)[MAX_SENSORS];
    unsigned long lastConversionStartedAt = 0;
    unsigned long lastSensorReadAt = 0;
    uint16_t conversionWaitMs = 0;
    int nextSensorIndex = 0;
    bool hasStartedConversion = false;
    bool conversionPending = false;
    bool readingSensors = false;
    bool hasReadSensor = false;

public:
    SensorManager(DallasTemperature &sensorBus,
                  SensorConfig (&sensorConfigs)[MAX_SENSORS],
                  float (&currentTemperatures)[MAX_SENSORS])
        : sensors(sensorBus),
          configs(sensorConfigs),
          temperatures(currentTemperatures) {}

    void begin() {
        sensors.begin();
        sensors.setWaitForConversion(false);
        for (int i = 0; i < MAX_SENSORS; i++) {
            temperatures[i] = configs[i].enabled && configs[i].simulated
                ? configs[i].simulatedTemperature
                : -999.0;
        }
    }

    bool update() {
        unsigned long now = millis();

        if (conversionPending) {
            if (now - lastConversionStartedAt < conversionWaitMs) {
                return false;
            }
            conversionPending = false;
            readingSensors = true;
            nextSensorIndex = 0;
            hasReadSensor = false;
        }

        if (readingSensors) {
            if (hasReadSensor && now - lastSensorReadAt < SENSOR_STAGGER_MS) {
                return false;
            }

            while (nextSensorIndex < MAX_SENSORS) {
                int index = nextSensorIndex++;
                if (!configs[index].enabled) {
                    temperatures[index] = -999.0;
                    continue;
                }

                if (configs[index].simulated) {
                    temperatures[index] = configs[index].simulatedTemperature;
                    continue;
                }

                float temperature = sensors.getTempC(configs[index].address);
                temperatures[index] = (temperature == DEVICE_DISCONNECTED_C)
                    ? -999.0
                    : temperature;
                lastSensorReadAt = now;
                hasReadSensor = true;
                break;
            }

            if (nextSensorIndex >= MAX_SENSORS) {
                readingSensors = false;
                hasReadSensor = false;
                return true;
            }
            return false;
        }

        if (hasStartedConversion &&
            now - lastConversionStartedAt < POLL_INTERVAL_MS) {
            return false;
        }

        sensors.requestTemperatures();
        lastConversionStartedAt = millis();
        conversionWaitMs = sensors.millisToWaitForConversion();
        hasStartedConversion = true;
        conversionPending = true;
        return false;
    }

    bool setAddress(int index, const String &address) {
        if (index < 0 || index >= MAX_SENSORS) {
            return false;
        }

        if (address.length() != 16) {
            reset(index);
            return false;
        }

        for (int byteIndex = 0; byteIndex < 8; byteIndex++) {
            configs[index].address[byteIndex] = strtoul(
                address.substring(byteIndex * 2, byteIndex * 2 + 2).c_str(),
                NULL,
                16);
        }
        if (index < PHYSICAL_SENSOR_COUNT) {
            temperatures[index] = -999.0;
        }
        return true;
    }

    void setSimulated(int index, bool simulated) {
        if (index < 0 || index >= MAX_SENSORS) {
            return;
        }

        configs[index].simulated = simulated;
        if (!configs[index].enabled) {
            temperatures[index] = -999.0;
        } else if (simulated) {
            temperatures[index] = configs[index].simulatedTemperature;
        } else {
            temperatures[index] = -999.0;
        }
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
        if (index < PHYSICAL_SENSOR_COUNT) {
            configs[index].simulated = false;
        }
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
            if (count >= PHYSICAL_SENSOR_COUNT) {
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

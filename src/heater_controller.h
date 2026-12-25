#ifndef HEATER_CONTROLLER_H
#define HEATER_CONTROLLER_H

#include <Arduino.h>
#include "config.h"

class HeaterController {
private:
    HeaterConfig &heater;
    unsigned long pwmCycleStartedAt = 0;
    bool outputState = false;

    void updateOutput() {
        bool shouldOutput = false;
        if (heater.enabled && heater.state && heater.powerPercent > 0) {
            if (heater.powerPercent >= 100) {
                shouldOutput = true;
            } else {
                unsigned long phase =
                    (millis() - pwmCycleStartedAt) % HEATER_PWM_PERIOD_MS;
                unsigned long onTime =
                    (HEATER_PWM_PERIOD_MS * heater.powerPercent) / 100;
                shouldOutput = phase < onTime;
            }
        }

        if (outputState != shouldOutput) {
            outputState = shouldOutput;
            digitalWrite(heater.pin, shouldOutput ? HIGH : LOW);
        }
    }

    bool writeState(bool state) {
        if (!heater.enabled) {
            return false;
        }

        bool changed = heater.state != state;
        heater.state = state;
        if (changed) {
            pwmCycleStartedAt = millis();
        }
        updateOutput();
        return changed;
    }

public:
    explicit HeaterController(HeaterConfig &heaterConfig)
        : heater(heaterConfig) {}

    void begin() {
        pwmCycleStartedAt = millis();
        pinMode(heater.pin, OUTPUT);
        digitalWrite(heater.pin, LOW);
        outputState = false;
        if (!heater.enabled) {
            heater.state = false;
        }
        updateOutput();
    }

    bool setEnabled(bool enabled) {
        if (heater.enabled == enabled) {
            return false;
        }

        heater.enabled = enabled;
        pinMode(heater.pin, OUTPUT);
        heater.state = false;
        updateOutput();
        return true;
    }

    bool setPowerPercent(int powerPercent) {
        if (powerPercent < 0 || powerPercent > 100 ||
            heater.powerPercent == powerPercent) {
            return false;
        }

        heater.powerPercent = static_cast<uint8_t>(powerPercent);
        pwmCycleStartedAt = millis();
        updateOutput();
        return true;
    }

    void update() {
        updateOutput();
    }

    bool toggle() {
        if (!heater.enabled) {
            return false;
        }
        return writeState(!heater.state);
    }

    bool setState(bool state) {
        return writeState(state);
    }

    void updateScenario(bool autoOn,
                        int sensorOnIndex,
                        float temperatureOn,
                        bool autoOff,
                        int sensorOffIndex,
                        float temperatureOff) {
        HeaterConfig::Scenario &scenario = heater.scenario;
        scenario.autoOn = autoOn && sensorOnIndex >= 0 && sensorOnIndex < MAX_SENSORS;
        scenario.sensorOnIdx = sensorOnIndex;
        scenario.tempOn = temperatureOn;
        scenario.autoOff = autoOff && sensorOffIndex >= 0 && sensorOffIndex < MAX_SENSORS;
        scenario.sensorOffIdx = sensorOffIndex;
        scenario.tempOff = temperatureOff;
    }

    bool process(const SensorConfig (&sensors)[MAX_SENSORS],
                 const float (&temperatures)[MAX_SENSORS]) {
        if (!heater.enabled) {
            return false;
        }

        HeaterConfig::Scenario &scenario = heater.scenario;
        bool shouldEnable = false;
        bool shouldDisable = false;

        if (scenario.autoOn &&
            scenario.sensorOnIdx >= 0 &&
            scenario.sensorOnIdx < MAX_SENSORS) {
            int sensorIndex = scenario.sensorOnIdx;
            if (sensors[sensorIndex].enabled &&
                temperatures[sensorIndex] != -999.0 &&
                temperatures[sensorIndex] < scenario.tempOn) {
                shouldEnable = true;
            }
        }

        if (scenario.autoOff &&
            scenario.sensorOffIdx >= 0 &&
            scenario.sensorOffIdx < MAX_SENSORS) {
            int sensorIndex = scenario.sensorOffIdx;
            if (sensors[sensorIndex].enabled &&
                temperatures[sensorIndex] != -999.0 &&
                temperatures[sensorIndex] > scenario.tempOff) {
                shouldDisable = true;
            }
        }

        if (shouldDisable) {
            return writeState(false);
        }
        if (shouldEnable) {
            return writeState(true);
        }
        return false;
    }
};

#endif

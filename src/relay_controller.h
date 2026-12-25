#ifndef RELAY_CONTROLLER_H
#define RELAY_CONTROLLER_H

#include <Arduino.h>
#include "config.h"

class RelayController {
private:
    RelayConfig (&relays)[MAX_RELAYS];
    unsigned long pwmCycleStartedAt = 0;
    bool outputState[MAX_RELAYS] = {};

    void updateOutput(int index) {
        if (index < 0 || index >= MAX_RELAYS) {
            return;
        }

        RelayConfig &relay = relays[index];
        bool shouldOutput = false;
        if (relay.enabled && relay.state && relay.powerPercent > 0) {
            if (relay.powerPercent >= 100) {
                shouldOutput = true;
            } else {
                unsigned long phase =
                    (millis() - pwmCycleStartedAt) % HEATER_PWM_PERIOD_MS;
                unsigned long onTime =
                    (HEATER_PWM_PERIOD_MS * relay.powerPercent) / 100;
                shouldOutput = phase < onTime;
            }
        }

        if (outputState[index] != shouldOutput) {
            outputState[index] = shouldOutput;
            digitalWrite(relay.pin, shouldOutput ? HIGH : LOW);
        }
    }

    bool writeState(int index, bool state) {
        if (index < 0 || index >= MAX_RELAYS || !relays[index].enabled) {
            return false;
        }

        bool changed = relays[index].state != state;
        relays[index].state = state;
        if (changed) {
            pwmCycleStartedAt = millis();
        }
        updateOutput(index);
        return changed;
    }

public:
    RelayController(RelayConfig (&relayConfigs)[MAX_RELAYS])
        : relays(relayConfigs) {}

    void begin() {
        pwmCycleStartedAt = millis();
        for (int i = 0; i < MAX_RELAYS; i++) {
            pinMode(relays[i].pin, OUTPUT);
            digitalWrite(relays[i].pin, LOW);
            outputState[i] = false;
            if (!relays[i].enabled) {
                relays[i].state = false;
            }
        }

        for (int i = 0; i < MAX_RELAYS; i++) {
            updateOutput(i);
        }
    }

    bool setEnabled(int index, bool enabled) {
        if (index < 0 || index >= MAX_RELAYS ||
            relays[index].enabled == enabled) {
            return false;
        }

        relays[index].enabled = enabled;
        pinMode(relays[index].pin, OUTPUT);
        relays[index].state = false;
        updateOutput(index);
        return true;
    }

    bool setPowerPercent(int index, int powerPercent) {
        if (index < 0 || index >= MAX_RELAYS ||
            powerPercent < 0 || powerPercent > 100) {
            return false;
        }

        RelayConfig &relay = relays[index];
        if (relay.powerPercent == powerPercent) {
            return false;
        }

        relay.powerPercent = static_cast<uint8_t>(powerPercent);
        pwmCycleStartedAt = millis();
        updateOutput(index);
        return true;
    }

    void update() {
        for (int i = 0; i < MAX_RELAYS; i++) {
            updateOutput(i);
        }
    }

    bool toggle(int index) {
        if (index < 0 || index >= MAX_RELAYS || !relays[index].enabled) {
            return false;
        }
        return writeState(index, !relays[index].state);
    }

    bool setState(int index, bool state) {
        return writeState(index, state);
    }

    bool updateScenario(int index,
                        bool autoOn,
                        int sensorOnIndex,
                        float temperatureOn,
                        bool autoOff,
                        int sensorOffIndex,
                        float temperatureOff) {
        if (index < 0 || index >= MAX_RELAYS) {
            return false;
        }

        RelayConfig::Scenario &scenario = relays[index].scenario;
        scenario.autoOn = autoOn && sensorOnIndex >= 0 && sensorOnIndex < MAX_SENSORS;
        scenario.sensorOnIdx = sensorOnIndex;
        scenario.tempOn = temperatureOn;
        scenario.autoOff = autoOff && sensorOffIndex >= 0 && sensorOffIndex < MAX_SENSORS;
        scenario.sensorOffIdx = sensorOffIndex;
        scenario.tempOff = temperatureOff;
        return true;
    }

    bool process(const SensorConfig (&sensors)[MAX_SENSORS],
                 const float (&temperatures)[MAX_SENSORS]) {
        bool changed = false;

        for (int i = 0; i < MAX_RELAYS; i++) {
            if (!relays[i].enabled) {
                continue;
            }

            RelayConfig::Scenario &scenario = relays[i].scenario;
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
                changed |= writeState(i, false);
            } else if (shouldEnable) {
                changed |= writeState(i, true);
            }
        }

        return changed;
    }
};

#endif

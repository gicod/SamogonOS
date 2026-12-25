#ifndef BUZZER_CONTROLLER_H
#define BUZZER_CONTROLLER_H

#include <Arduino.h>
#include "config.h"

class BuzzerController {
private:
    BuzzerConfig &config;
    const SensorConfig (&sensors)[MAX_SENSORS];
    const float (&temperatures)[MAX_SENSORS];
    bool alarmActive[BUZZER_SCENARIO_COUNT] = {};
    bool armed[BUZZER_SCENARIO_COUNT] = {};
    bool firedThisBoot[BUZZER_SCENARIO_COUNT] = {};
    bool outputState = false;

    void updateOutput() {
        bool shouldSound = false;
        for (int i = 0; i < BUZZER_SCENARIO_COUNT; i++) {
            shouldSound |= alarmActive[i];
        }

        if (outputState != shouldSound) {
            outputState = shouldSound;
            digitalWrite(PIN_BUZZER, shouldSound ? HIGH : LOW);
        }
    }

public:
    BuzzerController(BuzzerConfig &buzzerConfig,
                     const SensorConfig (&sensorConfigs)[MAX_SENSORS],
                     const float (&currentTemperatures)[MAX_SENSORS])
        : config(buzzerConfig),
          sensors(sensorConfigs),
          temperatures(currentTemperatures) {}

    void begin() {
        digitalWrite(PIN_BUZZER, LOW);
        pinMode(PIN_BUZZER, OUTPUT);
        digitalWrite(PIN_BUZZER, LOW);
        outputState = false;

        for (int i = 0; i < BUZZER_SCENARIO_COUNT; i++) {
            alarmActive[i] = false;
            armed[i] = true;
            firedThisBoot[i] = false;
        }
    }

    void process() {
        for (int i = 0; i < BUZZER_SCENARIO_COUNT; i++) {
            BuzzerScenarioConfig &scenario = config.scenarios[i];
            if (!scenario.enabled) {
                alarmActive[i] = false;
                armed[i] = true;
                continue;
            }

            int sensorIndex = scenario.sensorIndex;
            if (sensorIndex < 0 || sensorIndex >= MAX_SENSORS ||
                !sensors[sensorIndex].enabled ||
                temperatures[sensorIndex] == -999.0) {
                continue;
            }

            if (temperatures[sensorIndex] <= scenario.threshold) {
                if (i == 2) {
                    armed[i] = true;
                    alarmActive[i] = false;
                }
            } else if (i < 2 && !firedThisBoot[i]) {
                alarmActive[i] = true;
                firedThisBoot[i] = true;
            } else if (i == 2 && armed[i]) {
                alarmActive[i] = true;
                armed[i] = false;
            }
        }

        updateOutput();
    }

    bool configure(int scenarioIndex, bool enabled, int sensorIndex, float threshold) {
        if (scenarioIndex < 0 || scenarioIndex >= BUZZER_SCENARIO_COUNT ||
            sensorIndex < -1 || sensorIndex >= MAX_SENSORS) {
            return false;
        }

        BuzzerScenarioConfig &scenario = config.scenarios[scenarioIndex];
        bool changed = scenario.enabled != enabled ||
                       scenario.sensorIndex != sensorIndex ||
                       scenario.threshold != threshold;
        scenario.enabled = enabled;
        scenario.sensorIndex = sensorIndex;
        scenario.threshold = threshold;

        if (!enabled) {
            alarmActive[scenarioIndex] = false;
        } else if (changed && scenarioIndex == 2) {
            armed[scenarioIndex] = true;
        }
        process();
        return true;
    }

    bool acknowledge(int scenarioIndex) {
        if (scenarioIndex < 0 || scenarioIndex >= BUZZER_SCENARIO_COUNT ||
            !alarmActive[scenarioIndex]) {
            return false;
        }

        alarmActive[scenarioIndex] = false;
        updateOutput();
        return true;
    }

    bool isAlarmActive(int scenarioIndex) const {
        return scenarioIndex >= 0 &&
               scenarioIndex < BUZZER_SCENARIO_COUNT &&
               alarmActive[scenarioIndex];
    }

    bool anyAlarmActive() const {
        for (int i = 0; i < BUZZER_SCENARIO_COUNT; i++) {
            if (alarmActive[i]) {
                return true;
            }
        }
        return false;
    }

    void reset() {
        for (int i = 0; i < BUZZER_SCENARIO_COUNT; i++) {
            config.scenarios[i].enabled = false;
            config.scenarios[i].sensorIndex = -1;
            config.scenarios[i].threshold = 0;
            alarmActive[i] = false;
            armed[i] = true;
        }
        updateOutput();
    }
};

#endif

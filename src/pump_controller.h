#ifndef PUMP_CONTROLLER_H
#define PUMP_CONTROLLER_H

#include <Arduino.h>
#include "config.h"

class PumpController {
private:
    PumpConfig &config;
    unsigned long cycleStartedAt = 0;

public:
    explicit PumpController(PumpConfig &pumpConfig)
        : config(pumpConfig) {}

    void begin() {
        digitalWrite(PIN_PUMP, LOW);
        pinMode(PIN_PUMP, OUTPUT);
        digitalWrite(PIN_PUMP, LOW);
        config.state = false;
        cycleStartedAt = millis();
    }

    bool setEnabled(bool enabled) {
        if (config.enabled == enabled) {
            return false;
        }

        config.enabled = enabled;
        cycleStartedAt = millis();
        update();
        return true;
    }

    bool setDutyPercent(int dutyPercent) {
        uint8_t boundedPercent = static_cast<uint8_t>(
            constrain(dutyPercent, 0, 100));
        if (config.dutyPercent == boundedPercent) {
            return false;
        }

        config.dutyPercent = boundedPercent;
        cycleStartedAt = millis();
        update();
        return true;
    }

    bool update() {
        bool shouldRun = false;
        unsigned long now = millis();

        if (config.enabled && config.dutyPercent > 0) {
            if (config.dutyPercent >= 100) {
                shouldRun = true;
            } else {
                unsigned long elapsed = now - cycleStartedAt;
                if (elapsed >= PUMP_CYCLE_MS) {
                    cycleStartedAt += (elapsed / PUMP_CYCLE_MS) * PUMP_CYCLE_MS;
                    elapsed %= PUMP_CYCLE_MS;
                }

                unsigned long onTime =
                    (PUMP_CYCLE_MS * config.dutyPercent) / 100;
                shouldRun = elapsed < onTime;
            }
        }

        if (config.state == shouldRun) {
            return false;
        }

        config.state = shouldRun;
        digitalWrite(PIN_PUMP, shouldRun ? HIGH : LOW);
        return true;
    }
};

#endif

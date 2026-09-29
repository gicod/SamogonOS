#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <WiFiManager.h>
#include "config.h"

class SmartWiFiManager {
private:
    WiFiManager wm;
public:
    void init() {
        Serial.println("[WiFi] Initializing SamogonOS...");
        
        // Статический IP для точки доступа
        wm.setAPStaticIPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
        
        if (!wm.autoConnect(AP_SSID, AP_PASSWORD)) {
            Serial.println("[WiFi] Failed to connect and hit timeout");
            delay(3000);
            ESP.restart();
        }
        
        Serial.print("[WiFi] Connected! IP: ");
        Serial.println(WiFi.localIP());
    }

    void process() {
        wm.process();
    }
};

#endif
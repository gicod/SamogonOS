#ifndef WEB_INTERFACE_H
#define WEB_INTERFACE_H

#include <ESP8266WebServer.h>
#include "config.h"

// Объявляем внешние глобальные переменные
extern ESP8266WebServer server;
extern float temp_black, temp_yellow, temp_green, temp_red;
extern bool relay_states[4];
extern String system_status_msg;

const char PAGE_STYLE[] PROGMEM = R"rawliteral(
<style>
  body { background-color: #2d2d2d; color: #e0e0e0; font-family: 'Segoe UI', sans-serif; margin: 0; padding: 20px; }
  h1 { color: #ff9f43; text-align: center; font-weight: 300; letter-spacing: 2px; margin-bottom: 30px; }
  .card { background: #3a3a3a; border-radius: 12px; padding: 20px; margin-bottom: 20px; box-shadow: 0 4px 6px rgba(0,0,0,0.3); }
  .sensor-row { display: flex; justify-content: space-between; align-items: center; padding: 12px 0; border-bottom: 1px solid #444; }
  .sensor-val { font-size: 1.4em; color: #ff9f43; font-weight: bold; }
  .btn { background: #ff9f43; color: #2d2d2d; border: none; padding: 12px 20px; border-radius: 6px; cursor: pointer; font-weight: bold; width: 100%; margin-top: 10px; transition: 0.2s; }
  .btn:hover { background: #ffb166; }
  .status-box { background: #222; border-left: 4px solid #ff9f43; padding: 15px; margin-top: 15px; border-radius: 4px; min-height: 24px; }
  .relay-indicator { display: inline-block; width: 10px; height: 10px; border-radius: 50%; margin-right: 10px; }
  .r-on { background: #2ecc71; box-shadow: 0 0 8px #2ecc71; }
  .r-off { background: #555; }
</style>
)rawliteral";

void setupWebServer() {
    // Главная страница
    server.on("/", []() {
        String html = "<!DOCTYPE html><html><head>";
        // ВАЖНО: Явно указываем кодировку UTF-8 для корректного отображения русского текста
        html += "<meta charset='UTF-8'>"; 
        html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
        html += FPSTR(PAGE_STYLE);
        html += "</head><body>";
        html += "<h1>SAMOGON OS</h1>";
        
        html += "<div class='status-box'><strong>Статус:</strong> " + system_status_msg + "</div>";

        html += "<div class='card'><h3>🌡️ Температуры</h3>";
        html += "<div class='sensor-row'><span>Черный (Колонна)</span><span class='sensor-val'>" + String(temp_black, 1) + "°C</span></div>";
        html += "<div class='sensor-row'><span>Желтый</span><span class='sensor-val'>" + String(temp_yellow, 1) + "°C</span></div>";
        html += "<div class='sensor-row'><span>Зеленый (Охл.)</span><span class='sensor-val'>" + String(temp_green, 1) + "°C</span></div>";
        html += "<div class='sensor-row'><span>Красный (Вода)</span><span class='sensor-val'>" + String(temp_red, 1) + "°C</span></div>";
        html += "</div>";

        const char* relay_names[] = {"Питание", "Реле 2", "Охлаждение", "Доп. Вода"};
        html += "<div class='card'><h3>⚡ Управление</h3>";
        for(int i=0; i<4; i++) {
            String led_class = relay_states[i] ? "r-on" : "r-off";
            String state_text = relay_states[i] ? "[ВКЛ]" : "[ВЫКЛ]";
            
            html += "<button class='btn' onclick=\"fetch('/relay/" + String(i+1) + "')\">";
            html += "<span class='relay-indicator " + led_class + "'></span>";
            // Исправленная конкатенация строк
            html += String(relay_names[i]) + " " + state_text + "</button>";
        }
        html += "</div>";

        html += "<script>setTimeout(()=>location.reload(), 3000);</script>";
        html += "</body></html>";
        
        // Отправляем ответ с явным указанием Content-Type и charset=UTF-8
        server.send(200, "text/html; charset=utf-8", html);
    });

    // Обработчики реле
    server.on("/relay/1", []() { relay_states[0] = !relay_states[0]; digitalWrite(PIN_RELAY_1, relay_states[0]); server.send(200); });
    server.on("/relay/2", []() { relay_states[1] = !relay_states[1]; digitalWrite(PIN_RELAY_2, relay_states[1]); server.send(200); });
    server.on("/relay/3", []() { relay_states[2] = !relay_states[2]; digitalWrite(PIN_RELAY_3, relay_states[2]); server.send(200); });
    server.on("/relay/4", []() { relay_states[3] = !relay_states[3]; digitalWrite(PIN_RELAY_4, relay_states[3]); server.send(200); });

    server.begin();
    Serial.println("[Web] HTTP server started");
}

#endif
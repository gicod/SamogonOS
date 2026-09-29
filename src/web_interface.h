#ifndef WEB_INTERFACE_H
#define WEB_INTERFACE_H

#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "config.h"
#include "storage.h"

#define SAMOGON_OS_VERSION "v0.31"

extern ESP8266WebServer server;
extern OneWire oneWire;
extern DallasTemperature sensors;
extern SensorConfig currentSensors[MAX_SENSORS];
extern RelayConfig currentRelays[MAX_RELAYS];
extern ConfigStorage storage;
extern float currentTemps[MAX_SENSORS];

ESP8266HTTPUpdateServer httpUpdater;

const char MAIN_STYLE[] PROGMEM = R"rawliteral(
<style>
  body { background-color: #2d2d2d; color: #e0e0e0; font-family: 'Segoe UI', sans-serif; margin: 0; padding: 0; display: flex; flex-direction: column; min-height: 100vh; }
  .navbar { display: flex; justify-content: center; gap: 10px; padding: 15px; background: #222; border-bottom: 2px solid #ff9f43; flex-wrap: wrap; }
  .nav-btn { background: transparent; color: #aaa; border: 1px solid #444; padding: 10px 20px; border-radius: 6px; cursor: pointer; font-weight: bold; transition: 0.2s; text-decoration: none; display: inline-block; }
  .nav-btn.active { background: #ff9f43; color: #2d2d2d; border-color: #ff9f43; }
  .nav-btn:hover:not(.active) { border-color: #ff9f43; color: #fff; }
  .container { max-width: 600px; margin: 20px auto; padding: 0 15px; flex: 1; }
  .center-title { color: #ff9f43; font-size: 1.2em; margin-bottom: 15px; text-align: center; border-left: none; padding-left: 0; letter-spacing: 1px; font-weight: 600; }
  .card { background: #3a3a3a; border-radius: 12px; padding: 20px; margin-bottom: 20px; box-shadow: 0 4px 6px rgba(0,0,0,0.3); }
  
  /* Стили для строк настроек */
  .config-row { display: flex; gap: 10px; align-items: center; margin-bottom: 10px; padding-bottom: 10px; border-bottom: 1px solid #444; }
  .config-row:last-child { border-bottom: none; margin-bottom: 0; padding-bottom: 0; }
  .config-label { width: 90px; font-size: 0.9em; color: #aaa; }
  .setting-input { background: #222; color: #fff; border: 1px solid #555; padding: 8px; border-radius: 6px; font-size: 0.9em; box-sizing: border-box; outline: none; }
  .setting-input:focus { border-color: #ff9f43; }
  .input-select { flex: 1; }
  
  /* Toggle Switch */
  .toggle-switch { position: relative; width: 50px; height: 26px; }
  .toggle-switch input { opacity: 0; width: 0; height: 0; }
  .slider { position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background-color: #555; transition: .4s; border-radius: 26px; }
  .slider:before { position: absolute; content: ""; height: 20px; width: 20px; left: 3px; bottom: 3px; background-color: white; transition: .4s; border-radius: 50%; }
  input:checked + .slider { background-color: #ff9f43; }
  input:checked + .slider:before { transform: translateX(24px); }

  /* --- ГЛАВНЫЙ ЭКРАН: СТИЛИ ДЛЯ НАЗВАНИЙ И КНОПОК --- */
  
  /* Белый шрифт для названий датчиков и реле */
  .item-name { 
    color: #ffffff; 
    font-weight: 600; 
    font-size: 1.05em; 
    letter-spacing: 0.5px;
  }

  .sensor-row, .relay-item { display: flex; justify-content: space-between; align-items: center; padding: 12px 0; border-bottom: 1px solid #444; }
  .sensor-row:last-child, .relay-item:last-child { border-bottom: none; }
  
  .sensor-val { font-size: 1.3em; color: #ff9f43; font-weight: bold; }
  .sensor-error { color: #e74c3c; font-size: 0.9em; }
  
  /* Кнопки реле */
  .btn-relay { 
    background: #ffffff; /* Белый фон для ВЫКЛ */
    color: #2d2d2d;      /* Темный текст */
    border: none; 
    padding: 8px 16px; 
    border-radius: 6px; 
    cursor: pointer; 
    font-weight: bold; 
    transition: 0.2s; 
    min-width: 80px; 
    box-shadow: 0 2px 4px rgba(0,0,0,0.2);
  }
  
  /* Красный фон для ВКЛ */
  .btn-relay.on { 
    background: #e74c3c; /* Красный цвет */
    color: #ffffff;      /* Белый текст */
    box-shadow: 0 0 12px rgba(231, 76, 60, 0.4); /* Красное свечение */
  }
  
  .update-card { background: #3a3a3a; border: 2px dashed #555; border-radius: 12px; padding: 25px; margin-bottom: 20px; text-align: center; box-shadow: 0 4px 6px rgba(0,0,0,0.3); }
  .update-form-wrapper { display: flex; flex-direction: column; align-items: center; gap: 10px; margin-top: 15px; }
  .update-input-file { background: #222; color: #aaa; border: 1px solid #444; padding: 8px; border-radius: 6px; width: 60%; text-align: center; font-size: 0.9em; }
  .update-btn-small { background: #ff9f43; color: #2d2d2d; border: none; padding: 8px 25px; border-radius: 6px; font-weight: bold; cursor: pointer; font-size: 0.95em; transition: 0.2s; }
  .update-btn-small:hover { background: #ffb166; }
  .version-info { color: #777; font-size: 0.8em; margin-top: 15px; }
  .footer { text-align: center; padding: 20px; color: #666; font-size: 0.8em; border-top: 1px solid #333; margin-top: auto; background: #222; }
  .footer span { color: #ff9f43; font-weight: bold; }
</style>
)rawliteral";

void setupWebServer() {
    httpUpdater.setup(&server, "/update", "admin", "samogon"); 

    server.on("/style.css", []() {
        server.send(200, "text/css; charset=utf-8", FPSTR(MAIN_STYLE));
    });

    // --- ГЛАВНЫЙ ЭКРАН ---
    server.on("/", []() {
        String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1'>";
        html += "<link rel='stylesheet' href='/style.css'></head><body>";
        html += "<div class='navbar'><a href='/' class='nav-btn active'>Самогон OS</a>";
        html += "<a href='/settings' class='nav-btn'>Настройки</a></div>";
        html += "<div class='container'>";
        
        // Датчики
        html += "<div class='card'><h2 class='center-title'>Датчики температуры</h2>";
        bool hasSensors = false;
        for(int i=0; i<MAX_SENSORS; i++) {
            if(currentSensors[i].enabled) {
                hasSensors = true;
                String valStr = (currentTemps[i] == -999.0) ? "Ошибка" : String(currentTemps[i], 1) + " °C";
                String cls = (currentTemps[i] == -999.0) ? "sensor-error" : "sensor-val";
                
                // Используем класс item-name для белого цвета названия
                html += "<div class='sensor-row'><span class='item-name'>" + String(DEFAULT_SENSOR_NAMES[i]) + "</span><span class='" + cls + "'>" + valStr + "</span></div>";
            }
        }
        if(!hasSensors) html+="<p style='color:#777;text-align:center;padding:10px'>Нет активных датчиков</p>";
        html += "</div>";

        // Реле
        html += "<div class='card'><h2 class='center-title'>Реле</h2>";
        bool hasRelays = false;
        for(int i=0; i<MAX_RELAYS; i++) {
            if(currentRelays[i].enabled) {
                hasRelays = true;
                String btnClass = currentRelays[i].state ? "btn-relay on" : "btn-relay";
                String btnText = currentRelays[i].state ? "ВКЛ" : "ВЫКЛ";
                
                // Используем класс item-name для белого цвета названия
                html += "<div class='relay-item'><span class='item-name'>" + String(DEFAULT_RELAY_NAMES[i]) + "</span>";
                html += "<button class='" + btnClass + "' onclick=\"toggleRelay(" + String(i) + ")\">" + btnText + "</button></div>";
            }
        }
        if(!hasRelays) html+="<p style='color:#777;text-align:center;padding:10px'>Нет активных реле</p>";
        html += "</div></div>";
        
        html += "<div class='footer'>Samogon OS <span>" + String(SAMOGON_OS_VERSION) + "</span> | © 2026</div>";
        html += "<script>function toggleRelay(i){fetch('/api/relay/toggle?i='+i).then(()=>setTimeout(()=>location.reload(),300))}setTimeout(()=>location.reload(),5000)</script></body></html>";
        server.send(200, "text/html; charset=utf-8", html);
    });

    // --- СТРАНИЦА НАСТРОЕК ---
    server.on("/settings", []() {
        String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1'>";
        html += "<link rel='stylesheet' href='/style.css'></head><body>";
        html += "<div class='navbar'><a href='/' class='nav-btn'>Самогон OS</a>";
        html += "<a href='/settings' class='nav-btn active'>Настройки</a></div>";
        html += "<div class='container'>";

        // Настройка датчиков
        html += "<div class='card'><h2 class='center-title'>Настройка датчиков</h2>";
        for(int i=0; i<MAX_SENSORS; i++) {
            String checked = currentSensors[i].enabled ? "checked" : "";
            html += "<div class='config-row'>";
            html += "<span class='config-label'>" + String(DEFAULT_SENSOR_NAMES[i]) + "</span>";
            html += "<select class='setting-input input-select' id='s_addr_" + String(i) + "'><option value=''>-- Адрес --</option></select>";
            html += "<label class='toggle-switch'><input type='checkbox' id='s_en_" + String(i) + "' " + checked + "><span class='slider'></span></label>";
            html += "</div>";
        }
        html += "<button class='nav-btn active' onclick='saveSensors()' style='width:100%;margin-top:15px;padding:12px'>Сохранить датчики</button>";
        html += "</div>";

        // Настройка реле
        html += "<div class='card'><h2 class='center-title'>Настройка реле</h2>";
        for(int i=0; i<MAX_RELAYS; i++) {
            String checked = currentRelays[i].enabled ? "checked" : "";
            html += "<div class='config-row'>";
            html += "<span class='config-label'>" + String(DEFAULT_RELAY_NAMES[i]) + "</span>";
            // Пин фиксирован, показываем его как текст для информации
            html += "<span style='flex:1; color:#777; font-size:0.9em; text-align:center;'>Пин: " + String(AVAILABLE_RELAY_PINS[i]) + "</span>";
            html += "<label class='toggle-switch'><input type='checkbox' id='r_en_" + String(i) + "' " + checked + "><span class='slider'></span></label>";
            html += "</div>";
        }
        html += "<button class='nav-btn active' onclick='saveRelays()' style='width:100%;margin-top:15px;padding:12px'>Сохранить реле</button>";
        html += "</div>";

        // Обновление
        html += "<div class='update-card'><h2 class='center-title'>Обновление прошивки</h2>";
        html += "<p style='color:#aaa;margin:0 0 5px 0;font-size:0.95em'>Загрузите firmware.bin</p>";
        html += "<div class='update-form-wrapper'><form method='POST' action='/update' enctype='multipart/form-data' style='width:100%;display:flex;flex-direction:column;align-items:center;gap:10px'>";
        html += "<input type='file' name='update' accept='.bin' required class='update-input-file'>";
        html += "<button type='submit' class='update-btn-small'>Начать обновление</button></form></div>";
        html += "<p class='version-info'>Устройство перезагрузится автоматически</p></div>";

        html += "<div class='footer'>Samogon OS <span>" + String(SAMOGON_OS_VERSION) + "</span> | © 2026</div>";

        // --- JAVASCRIPT ---
        html += "<script>";
        
        // 1. Загрузка адресов датчиков при открытии страницы
        html += "function loadAddrs(){fetch('/api/scan').then(r=>r.json()).then(d=>{";
        html += "for(let i=0;i<6;i++){";
        html += "let sel=document.getElementById('s_addr_'+i);";
        html += "let opts='<option value=\"\">-- Не выбран --</option>';";
        // Здесь мы должны знать текущий адрес датчика, чтобы выбрать его в списке.
        // Так как мы не храним адрес в HTML, нам нужно получить его с сервера или передать в шаблон.
        // Для простоты в этом примере мы просто заполняем список найденными адресами.
        // Чтобы выделить текущий, нужен API /api/config, но мы его убрали для экономии.
        // Поэтому пользователь должен будет выбрать адрес заново, если он не совпадает с первым в списке.
        // ИЛИ мы можем добавить простой API для получения текущих адресов.
        html += "d.forEach(a=>{opts+=`<option value='${a}'>${a}</option>`});";
        html += "sel.innerHTML=opts;"; 
        html += "}});}";

        // 2. Функция сохранения ДАТЧИКОВ (Отправляем только addr и enabled)
        html += "function saveSensors(){";
        html += "let data=[];";
        html += "for(let i=0;i<6;i++){";
        html += "data.push({a:document.getElementById('s_addr_'+i).value, e:document.getElementById('s_en_'+i).checked});";
        html += "}";
        html += "fetch('/api/sensors/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)})";
        html += ".then(r=>r.text()).then(t=>{alert('Датчики сохранены: '+t); location.reload();});";
        html += "}";

        // 3. Функция сохранения РЕЛЕ (Отправляем только enabled)
        html += "function saveRelays(){";
        html += "let data=[];";
        html += "for(let i=0;i<4;i++){";
        html += "data.push({e:document.getElementById('r_en_'+i).checked});";
        html += "}";
        html += "fetch('/api/relays/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)})";
        html += ".then(r=>r.text()).then(t=>{alert('Реле сохранены: '+t); location.reload();});";
        html += "}";

        html += "loadAddrs();";
        html += "</script></body></html>";
        server.send(200, "text/html; charset=utf-8", html);
    });

    // --- API: Сканирование шины ---
    server.on("/api/scan", []() {
        String json="["; DeviceAddress addr; int c=0;
        while(sensors.getAddress(addr,c)&&c<MAX_SENSORS){
            if(c>0)json+=","; json+="\"";
            for(int i=0;i<8;i++){char b[3];sprintf(b,"%02X",addr[i]);json+=b;}
            json+="\""; c++;
        }
        json+="]"; server.send(200,"application/json",json);
    });

    // --- API: Сохранение ДАТЧИКОВ ---
    server.on("/api/sensors/save", HTTP_POST, []() {
        if (server.hasArg("plain")) {
            String body = server.arg("plain");
            StaticJsonDocument<512> doc;
            deserializeJson(doc, body);
            
            for(int i=0; i<MAX_SENSORS; i++) {
                JsonObject obj = doc[i];
                currentSensors[i].enabled = obj["e"].as<bool>();
                
                String addr = obj["a"].as<String>();
                if(addr.length() == 16) {
                    for(int b=0; b<8; b++) {
                        currentSensors[i].address[b] = strtoul(addr.substring(b*2, b*2+2).c_str(), NULL, 16);
                    }
                } else {
                    for(int b=0; b<8; b++) currentSensors[i].address[b] = 0;
                }
            }
            
            // ВОТ ЭТА СТРОКА СОХРАНЯЕТ ДАННЫЕ В ПАМЯТЬ
            storage.saveSensors(currentSensors); 
            
            server.send(200, "text/plain", "OK");
        } else {
            server.send(400, "text/plain", "No Data");
        }
    });

    // --- API: Сохранение РЕЛЕ ---
    server.on("/api/relays/save", HTTP_POST, []() {
        if (server.hasArg("plain")) {
            String body = server.arg("plain");
            StaticJsonDocument<256> doc; // Для реле нужно совсем мало памяти
            DeserializationError error = deserializeJson(doc, body);
            
            if (error) {
                server.send(400, "text/plain", "JSON Error");
                return;
            }
            
            for(int i=0; i<MAX_RELAYS; i++) {
                JsonObject obj = doc[i];
                bool newEnabled = obj["e"].as<bool>();
                
                // Если статус изменился, обновляем пин
                if(currentRelays[i].enabled != newEnabled) {
                    currentRelays[i].enabled = newEnabled;
                    if(newEnabled) {
                        pinMode(currentRelays[i].pin, OUTPUT);
                        digitalWrite(currentRelays[i].pin, LOW); // Сброс при включении
                        currentRelays[i].state = false;
                    }
                }
            }
            storage.saveRelays(currentRelays);
            server.send(200, "text/plain", "OK");
        } else {
            server.send(400, "text/plain", "No Data");
        }
    });

    // --- API: Переключение реле ---
    server.on("/api/relay/toggle", []() {
        if(!server.hasArg("i")){server.send(400);return;}
        int idx=server.arg("i").toInt();
        if(idx>=0 && idx<MAX_RELAYS && currentRelays[idx].enabled){
            currentRelays[idx].state=!currentRelays[idx].state;
            digitalWrite(currentRelays[idx].pin, currentRelays[idx].state);
            // Состояние реле (ВКЛ/ВЫКЛ) можно не сохранять в EEPROM, если не нужно помнить после перезагрузки.
            // Но если нужно, раскомментируйте: storage.saveRelays(currentRelays); 
        }
        server.send(200);
    });

    server.begin();
    Serial.println("[Web] HTTP server started");
}

#endif
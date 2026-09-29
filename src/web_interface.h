#ifndef WEB_INTERFACE_H
#define WEB_INTERFACE_H

#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "config.h"
#include "storage.h"

#define SAMOGON_OS_VERSION "v0.5.6"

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
  html, body { background-color: #2d2d2d; color: #e0e0e0; font-family: 'Segoe UI', sans-serif; margin: 0; padding: 0; min-height: 100vh; display: flex; flex-direction: column; }
  
  .navbar { display: flex; justify-content: center; gap: 10px; padding: 15px 10px; max-width: 600px; margin: 0 auto; width: 100%; box-sizing: border-box; }
  .nav-btn { flex: 1; background: #3a3a3a; color: #aaa; border: none; padding: 12px 0; border-radius: 8px; cursor: pointer; font-weight: bold; text-decoration: none; font-size: 0.9em; text-align: center; transition: 0.2s; box-shadow: 0 2px 4px rgba(0,0,0,0.2); }
  .nav-btn.active { background: #ff9f43; color: #2d2d2d; box-shadow: 0 0 10px rgba(255, 159, 67, 0.3); }
  .nav-btn:hover:not(.active) { background: #444; color: #fff; }
  
  .container { max-width: 600px; margin: 0 auto; padding: 0 10px 20px 10px; flex: 1; width: 100%; box-sizing: border-box; }
  .grid { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
  
  .widget-card { background: #3a3a3a; border-radius: 10px; padding: 15px; display: flex; flex-direction: column; justify-content: space-between; align-items: center; box-shadow: 0 2px 5px rgba(0,0,0,0.2); min-height: 80px; }
  .widget-name { color: #ffffff; font-size: 0.85em; font-weight: 600; margin-bottom: 8px; text-align: center; opacity: 0.9; }
  .widget-value { font-size: 1.4em; color: #ff9f43; font-weight: bold; }
  .widget-error { color: #e74c3c; font-size: 0.9em; }
  .btn-relay { width: 100%; padding: 8px; border: none; border-radius: 6px; font-weight: bold; cursor: pointer; margin-top: 5px; transition: 0.2s; }
  .btn-off { background: #ffffff; color: #2d2d2d; }
  .btn-on { background: #e74c3c; color: #ffffff; box-shadow: 0 0 8px rgba(231, 76, 60, 0.4); }

  /* Настройки */
  .settings-card { background: #3a3a3a; border-radius: 12px; padding: 20px; margin-bottom: 20px; }
  .config-row { display: flex; gap: 8px; align-items: center; margin-bottom: 12px; padding-bottom: 12px; border-bottom: 1px solid #444; }
  .config-row:last-child { border-bottom: none; margin-bottom: 0; padding-bottom: 0; }
  .config-label { width: 75px; font-size: 0.85em; color: #fff; font-weight: bold; flex-shrink: 0; }
  
  .scan-btn { 
    flex: 1; background: #222; color: #ff9f43; border: 1px solid #555; 
    padding: 8px 5px; border-radius: 6px; font-size: 0.75em; cursor: pointer; 
    text-align: center; overflow: hidden; text-overflow: ellipsis; white-space: nowrap;
    font-family: monospace;
  }
  .scan-btn:hover { border-color: #ff9f43; background: #2a2a2a; }
  .scan-btn.has-addr { color: #fff; border-color: #444; }

  .reset-btn {
    background: transparent; border: 1px solid #555; color: #aaa;
    width: 30px; height: 30px; border-radius: 6px; cursor: pointer;
    display: flex; align-items: center; justify-content: center;
    font-size: 1.2em; padding: 0; transition: 0.2s; flex-shrink: 0;
  }
  .reset-btn:hover { border-color: #e74c3c; color: #e74c3c; background: rgba(231, 76, 60, 0.1); }

  .toggle-switch { position: relative; width: 40px; height: 22px; flex-shrink: 0; }
  .toggle-switch input { opacity: 0; width: 0; height: 0; }
  .slider { position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background-color: #555; transition: .4s; border-radius: 22px; }
  .slider:before { position: absolute; content: ""; height: 16px; width: 16px; left: 3px; bottom: 3px; background-color: white; transition: .4s; border-radius: 50%; }
  input:checked + .slider { background-color: #ff9f43; }
  input:checked + .slider:before { transform: translateX(18px); }
  input:disabled + .slider { background-color: #333; cursor: not-allowed; opacity: 0.5; }
  input:disabled + .slider:before { background-color: #777; }

  .update-card { background: #3a3a3a; border: 2px dashed #555; border-radius: 12px; padding: 20px; text-align: center; margin-top: 20px; }
  .update-input-file { background: #222; color: #aaa; border: 1px solid #444; padding: 6px; border-radius: 4px; width: 80%; margin-bottom: 10px; }
  .update-btn { background: #ff9f43; color: #2d2d2d; border: none; padding: 8px 20px; border-radius: 6px; font-weight: bold; cursor: pointer; }
  .footer { text-align: center; padding: 15px; color: #555; font-size: 0.75em; margin-top: auto; }
  .footer span { color: #ff9f43; }

  /* Минималистичное модальное окно */
  .modal { display: none; position: fixed; z-index: 100; left: 0; top: 0; width: 100%; height: 100%; background-color: rgba(0,0,0,0.8); }
  .modal-content { 
    background-color: #3a3a3a; margin: 15% auto; padding: 20px; 
    border: 1px solid #ff9f43; border-radius: 10px; width: 85%; max-width: 400px; 
    text-align: center; box-shadow: 0 0 20px rgba(255, 159, 67, 0.2); 
  }
  .modal-title { color: #ff9f43; margin-bottom: 20px; font-size: 1.1em; font-weight: bold; }
  
  /* Список адресов без лишнего текста */
  .addr-list { list-style: none; padding: 0; margin: 0 0 20px 0; max-height: 200px; overflow-y: auto; min-height: 50px; }
  .addr-item { 
    background: #222; margin: 8px 0; padding: 12px; border-radius: 6px; 
    cursor: pointer; color: #fff; border: 1px solid #444; transition: 0.2s; 
    font-family: monospace; font-size: 0.9em; 
  }
  .addr-item:hover { background: #ff9f43; color: #2d2d2d; border-color: #ff9f43; }
  
  .close-modal { 
    background: transparent; border: 1px solid #555; color: #aaa; 
    padding: 8px 25px; border-radius: 6px; cursor: pointer; transition: 0.2s; 
  }
  .close-modal:hover { border-color: #ff9f43; color: #fff; }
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
        html += "<div class='navbar'><a href='/' class='nav-btn active'>Самогон OS</a><a href='/settings' class='nav-btn'>Настройки</a></div>";
        html += "<div class='container'><div class='grid'>";

        for(int i=0; i<MAX_SENSORS; i++) {
            if(currentSensors[i].enabled) {
                // ИЗМЕНЕНИЕ ЗДЕСЬ:
                // 1. Точность увеличена до 2 знаков: String(..., 2)
                // 2. Добавлен символ градуса и C: + " °C"
                String valStr = (currentTemps[i] == -999.0) ? "---" : String(currentTemps[i], 2) + " °C";
                
                String cls = (currentTemps[i] == -999.0) ? "widget-error" : "widget-value";
                
                html += "<div class='widget-card'>";
                html += "<div class='widget-name'>" + String(DEFAULT_SENSOR_NAMES[i]) + "</div>";
                html += "<div class='" + cls + "'>" + valStr + "</div>";
                html += "</div>";
            }
        }

        for(int i=0; i<MAX_RELAYS; i++) {
            if(currentRelays[i].enabled) {
                String btnClass = currentRelays[i].state ? "btn-on" : "btn-off";
                html += "<div class='widget-card'><div class='widget-name'>" + String(DEFAULT_RELAY_NAMES[i]) + "</div>";
                html += "<button class='btn-relay " + btnClass + "' onclick=\"toggleRelay(" + String(i) + ")\">" + (currentRelays[i].state?"ВКЛ":"ВЫКЛ") + "</button></div>";
            }
        }

        html += "</div>";
        bool hasAny = false;
        for(int i=0; i<MAX_SENSORS; i++) if(currentSensors[i].enabled) hasAny = true;
        for(int i=0; i<MAX_RELAYS; i++) if(currentRelays[i].enabled) hasAny = true;
        if(!hasAny) html += "<p style='text-align:center; color:#777; margin-top:50px;'>Нет активных устройств.</p>";
        
        html += "</div><div class='footer'>Samogon OS <span>" + String(SAMOGON_OS_VERSION) + "</span></div>";
        html += "<script>function toggleRelay(i){fetch('/api/relay/toggle?i='+i).then(()=>setTimeout(()=>location.reload(),200))}setTimeout(()=>location.reload(),5000)</script></body></html>";
        server.send(200, "text/html; charset=utf-8", html);
    });

    // --- СТРАНИЦА НАСТРОЕК ---
    server.on("/settings", []() {
        String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1'>";
        html += "<link rel='stylesheet' href='/style.css'></head><body>";
        html += "<div class='navbar'><a href='/' class='nav-btn'>Самогон OS</a><a href='/settings' class='nav-btn active'>Настройки</a></div>";
        html += "<div class='container'><div class='settings-card'>";
        
        // Датчики
        for(int i=0; i<MAX_SENSORS; i++) {
            bool hasAddr = false;
            String addrDisplay = "Сканировать";
            
            for(int b=0; b<8; b++) if(currentSensors[i].address[b] != 0) hasAddr = true;
            
            if(hasAddr) {
                addrDisplay = "";
                for(int b=0; b<8; b++) { char buf[3]; sprintf(buf, "%02X", currentSensors[i].address[b]); addrDisplay += buf; }
            }

            String checked = currentSensors[i].enabled ? "checked" : "";
            String disabled = hasAddr ? "" : "disabled";
            String btnClass = hasAddr ? "scan-btn has-addr" : "scan-btn";
            
            html += "<div class='config-row'>";
            html += "<span class='config-label'>" + String(DEFAULT_SENSOR_NAMES[i]) + "</span>";
            html += "<button class='" + btnClass + "' id='s_btn_" + String(i) + "' onclick='openScanModal("+String(i)+")'>" + addrDisplay + "</button>";
            html += "<input type='hidden' id='s_addr_" + String(i) + "' value=''>";
            html += "<button class='reset-btn' onclick='resetSensor("+String(i)+")' title='Сбросить'>&times;</button>";
            html += "<label class='toggle-switch'><input type='checkbox' id='s_en_" + String(i) + "' " + checked + " " + disabled + " onchange='saveSensor("+String(i)+")'><span class='slider'></span></label>";
            html += "</div>";
        }

        // Реле
        for(int i=0; i<MAX_RELAYS; i++) {
            String checked = currentRelays[i].enabled ? "checked" : "";
            html += "<div class='config-row'>";
            html += "<span class='config-label'>" + String(DEFAULT_RELAY_NAMES[i]) + "</span>";
            html += "<span style='flex:1; color:#777; font-size:0.8em; text-align:center;'>Пин: D1</span>";
            html += "<label class='toggle-switch'><input type='checkbox' id='r_en_" + String(i) + "' " + checked + " onchange='saveRelay("+String(i)+")'><span class='slider'></span></label>";
            html += "</div>";
        }
        html += "</div>";

        // Обновление
        html += "<div class='update-card'><form method='POST' action='/update' enctype='multipart/form-data'>";
        html += "<input type='file' name='update' accept='.bin' required class='update-input-file'><br>";
        html += "<button type='submit' class='update-btn'>Обновить ПО</button></form></div>";

        html += "<div class='footer'>Samogon OS <span>" + String(SAMOGON_OS_VERSION) + "</span></div>";

        // Модальное окно (Минимализм)
        html += "<div id='scanModal' class='modal'><div class='modal-content'>";
        html += "<div class='modal-title'>Поиск датчиков</div>";
        // Убрали div scan-status
        html += "<ul class='addr-list' id='addrList'></ul>";
        html += "<button class='close-modal' onclick='closeScanModal()'>Закрыть</button>";
        html += "</div></div>";

        // --- JAVASCRIPT ---
        html += "<script>";
        
        html += "let scanInterval = null;";
        html += "let currentSensorIdx = -1;";
        html += "let foundAddresses = new Set();";

        html += "function openScanModal(idx){";
        html += "currentSensorIdx = idx;";
        html += "foundAddresses.clear();";
        html += "document.getElementById('addrList').innerHTML = '';"; // Очищаем список
        html += "document.getElementById('scanModal').style.display = 'block';";
        
        // Цикл опроса каждые 300мс
        html += "scanInterval = setInterval(() => { fetch('/api/scan').then(r=>r.json()).then(d=>{";
        html += "d.forEach(addr => {";
        html += "if(!foundAddresses.has(addr)){";
        html += "foundAddresses.add(addr);";
        html += "let li = document.createElement('li');";
        html += "li.className = 'addr-item';";
        html += "li.innerText = addr;";
        html += "li.onclick = function(){ selectAddress(addr); };";
        html += "document.getElementById('addrList').appendChild(li);";
        html += "}";
        html += "});";
        // Убрали обработку else (статус "не найдено")
        html += "}).catch(e=>{ console.log('Scan error'); }); }, 300);";
        html += "}";

        html += "function selectAddress(addr){";
        html += "if(currentSensorIdx === -1) return;";
        html += "document.getElementById('s_addr_'+currentSensorIdx).value = addr;";
        html += "let btn = document.getElementById('s_btn_'+currentSensorIdx);";
        html += "btn.innerText = addr;";
        html += "btn.classList.add('has-addr');";
        html += "let chk = document.getElementById('s_en_'+currentSensorIdx);";
        html += "chk.disabled = false;";
        html += "saveSensor(currentSensorIdx);";
        html += "closeScanModal();";
        html += "}";

        html += "function resetSensor(idx){";
        html += "if(!confirm('Сбросить настройки этого датчика?')) return;";
        html += "document.getElementById('s_addr_'+idx).value = '';";
        html += "let btn = document.getElementById('s_btn_'+idx);";
        html += "btn.innerText = 'Сканировать';";
        html += "btn.classList.remove('has-addr');";
        html += "let chk = document.getElementById('s_en_'+idx);";
        html += "chk.checked = false;";
        html += "chk.disabled = true;";
        html += "saveSensor(idx);";
        html += "}";

        html += "function closeScanModal(){";
        html += "if(scanInterval) { clearInterval(scanInterval); scanInterval = null; }";
        html += "document.getElementById('scanModal').style.display = 'none';";
        html += "currentSensorIdx = -1;";
        html += "}";

        html += "function saveSensor(i){fetch('/api/sensor/update',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({a:document.getElementById('s_addr_'+i).value,e:document.getElementById('s_en_'+i).checked,i:i})});}";
        html += "function saveRelay(i){fetch('/api/relay/update',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({e:document.getElementById('r_en_'+i).checked,i:i})});}";

        html += "function loadSavedAddrs(){fetch('/api/get_addrs').then(r=>r.json()).then(saved=>{";
        html += "for(let i=0;i<6;i++){";
        html += "if(saved[i]){";
        html += "document.getElementById('s_addr_'+i).value = saved[i];";
        html += "let btn = document.getElementById('s_btn_'+i);";
        html += "btn.innerText = saved[i];";
        html += "btn.classList.add('has-addr');";
        html += "}";
        html += "}";
        html += "});}";
        
        html += "loadSavedAddrs();";
        html += "</script></body></html>";
        server.send(200, "text/html; charset=utf-8", html);
    });

    // --- API ---
    server.on("/api/scan", []() {
        sensors.requestTemperatures(); 
        delay(50); 
        
        String json="["; 
        DeviceAddress addr; 
        int c=0;
        while(sensors.getAddress(addr, c)) {
            if(c >= MAX_SENSORS) break;
            if(c>0) json+=","; 
            json+="\"";
            for(int i=0;i<8;i++){
                char b[3]; 
                sprintf(b,"%02X",addr[i]); 
                json+=b;
            }
            json+="\""; 
            c++;
        }
        json+="]"; 
        server.send(200,"application/json",json);
    });

    server.on("/api/get_addrs", []() {
        String json="[";
        for(int i=0; i<MAX_SENSORS; i++) {
            if(i>0) json+=",";
            String addr = "";
            bool hasAddr = false;
            for(int b=0; b<8; b++) {
                if(currentSensors[i].address[b] != 0) hasAddr = true;
                char buf[3]; sprintf(buf, "%02X", currentSensors[i].address[b]);
                addr += buf;
            }
            if(hasAddr) json += "\"" + addr + "\"";
            else json += "null";
        }
        json+="]";
        server.send(200, "application/json", json);
    });

    server.on("/api/sensor/update", HTTP_POST, []() {
        if (server.hasArg("plain")) {
            StaticJsonDocument<256> doc; deserializeJson(doc, server.arg("plain"));
            int idx = doc["i"];
            if(idx >= 0 && idx < MAX_SENSORS) {
                currentSensors[idx].enabled = doc["e"];
                String addr = doc["a"];
                if(addr.length() == 16) {
                    for(int b=0; b<8; b++) currentSensors[idx].address[b] = strtoul(addr.substring(b*2, b*2+2).c_str(), NULL, 16);
                } else {
                    for(int b=0; b<8; b++) currentSensors[idx].address[b] = 0;
                    currentSensors[idx].enabled = false;
                }
                storage.saveSensors(currentSensors);
            }
        }
        server.send(200);
    });

    server.on("/api/relay/update", HTTP_POST, []() {
        if (server.hasArg("plain")) {
            StaticJsonDocument<128> doc; deserializeJson(doc, server.arg("plain"));
            int idx = doc["i"];
            if(idx >= 0 && idx < MAX_RELAYS) {
                bool newState = doc["e"];
                if(currentRelays[idx].enabled != newState) {
                    currentRelays[idx].enabled = newState;
                    if(newState) { pinMode(PIN_RELAY_1, OUTPUT); digitalWrite(PIN_RELAY_1, LOW); currentRelays[idx].state = false; }
                    storage.saveRelays(currentRelays);
                }
            }
        }
        server.send(200);
    });

    server.on("/api/relay/toggle", []() {
        if(!server.hasArg("i")){server.send(400);return;}
        int idx=server.arg("i").toInt();
        if(idx>=0 && idx<MAX_RELAYS && currentRelays[idx].enabled){
            currentRelays[idx].state=!currentRelays[idx].state;
            digitalWrite(PIN_RELAY_1, currentRelays[idx].state);
            storage.saveRelays(currentRelays);
        }
        server.send(200);
    });

    server.begin();
}

#endif
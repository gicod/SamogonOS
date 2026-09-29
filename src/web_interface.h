#ifndef WEB_INTERFACE_H
#define WEB_INTERFACE_H

#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "config.h"
#include "storage.h"

#define SAMOGON_OS_VERSION "v0.15"

extern ESP8266WebServer server;
extern OneWire oneWire;
extern DallasTemperature sensors;
extern SensorConfig currentSensors[MAX_SENSORS];
extern int sensorCount;
extern RelayConfig currentRelays[MAX_RELAYS];
extern int relayCount;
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
  
  .center-title { 
    color: #ff9f43; font-size: 1.2em; margin-bottom: 15px; text-align: center; 
    border-left: none; padding-left: 0; letter-spacing: 1px; font-weight: 600;
  }
  
  .card { background: #3a3a3a; border-radius: 12px; padding: 20px; margin-bottom: 20px; box-shadow: 0 4px 6px rgba(0,0,0,0.3); }
  
  /* ЕДИНЫЙ СТИЛЬ ДЛЯ ВСЕХ ПОЛЕЙ В НАСТРОЙКАХ */
  .setting-input {
    background: #222; color: #fff; border: 1px solid #555;
    padding: 10px 12px; border-radius: 6px; width: 100%;
    margin: 8px 0; font-size: 0.95em; box-sizing: border-box;
    outline: none; transition: border-color 0.2s;
  }
  .setting-input:focus { border-color: #ff9f43; }
  
  .sensor-row, .relay-item { display: flex; justify-content: space-between; align-items: center; padding: 12px 0; border-bottom: 1px solid #444; }
  .sensor-row:last-child, .relay-item:last-child { border-bottom: none; }
  
  .sensor-val { font-size: 1.3em; color: #ff9f43; font-weight: bold; }
  .sensor-error { color: #e74c3c; font-size: 0.9em; }
  
  .btn-relay { background: #444; color: #aaa; border: none; padding: 8px 16px; border-radius: 6px; cursor: pointer; font-weight: bold; transition: 0.2s; min-width: 80px; }
  .btn-relay.on { background: #ff9f43; color: #2d2d2d; box-shadow: 0 0 10px rgba(255,159,67,0.3); }
  
  /* Карточка обновления */
  .update-card { 
    background: #3a3a3a; border: 2px dashed #555; border-radius: 12px; 
    padding: 25px; margin-bottom: 20px; text-align: center;
    box-shadow: 0 4px 6px rgba(0,0,0,0.3);
  }
  
  /* Центрированная форма загрузки */
  .update-form-wrapper {
    display: flex; flex-direction: column; align-items: center; gap: 10px; margin-top: 15px;
  }
  .update-input-file {
    background: #222; color: #aaa; border: 1px solid #444;
    padding: 8px; border-radius: 6px; width: 60%; text-align: center;
    font-size: 0.9em;
  }
  .update-btn-small {
    background: #ff9f43; color: #2d2d2d; border: none;
    padding: 8px 25px; border-radius: 6px; font-weight: bold;
    cursor: pointer; font-size: 0.95em; transition: 0.2s;
  }
  .update-btn-small:hover { background: #ffb166; }
  
  .version-info { color: #777; font-size: 0.8em; margin-top: 15px; }
  .update-desc { color: #aaa; margin: 0 0 5px 0; font-size: 0.95em; }

  .footer { text-align: center; padding: 20px; color: #666; font-size: 0.8em; border-top: 1px solid #333; margin-top: auto; background: #222; }
  .footer span { color: #ff9f43; font-weight: bold; }
</style>
)rawliteral";

const char SETTINGS_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1'>
<link rel="stylesheet" href="/style.css">
</head><body>
<div class="navbar">
  <a href="/" class="nav-btn">Самогон OS</a>
  <a href="/settings" class="nav-btn active">Настройки</a>
</div>
<div class="container">
  <div class='card'>
    <h2 class="center-title">Настройка датчиков</h2>
    <div id='sensorList'></div>
    <select id='newSensorAddr' class="setting-input"><option value=''>-- Сканировать шину --</option></select>
    <input type='text' id='newSensorName' class="setting-input" placeholder='Название датчика'>
    <button class="nav-btn active" onclick='addSensor()' style="width:100%;margin-top:10px;padding:12px">Добавить датчик</button>
  </div>

  <div class='card'>
    <h2 class="center-title">Настройка реле</h2>
    <div id='relayList'></div>
    <select id='newRelayPin' class="setting-input"><option value="">Выберите пин</option></select>
    <input type='text' id='newRelayName' class="setting-input" placeholder='Название реле'>
    <button class="nav-btn active" onclick='addRelay()' style="width:100%;margin-top:10px;padding:12px">Добавить реле</button>
  </div>

  <div class="update-card">
    <h2 class="center-title">Обновление прошивки</h2>
    <p class="update-desc">Загрузите firmware.bin для обновления SamogonOS</p>
    <div class="update-form-wrapper">
      <form method='POST' action='/update' enctype='multipart/form-data' style="width:100%;display:flex;flex-direction:column;align-items:center;gap:10px">
        <input type='file' name='update' accept='.bin' required class="update-input-file">
        <button type='submit' class="update-btn-small">Начать обновление</button>
      </form>
    </div>
    <p class="version-info">После обновления устройство перезагрузится автоматически</p>
  </div>
</div>

<div class="footer">Samogon OS <span>%VERSION%</span> | © 2026</div>

<script>
function loadSettings(){
  fetch('/api/config').then(r=>r.json()).then(d=>{
    let sh=''; d.sensors.forEach((s,i)=>{sh+=`<div class="sensor-row"><span>${s.name}</span><button class="nav-btn" onclick='delSensor(${i})' style="padding:4px 10px;font-size:0.8em">✖</button></div>`});
    document.getElementById('sensorList').innerHTML=sh||'<p style="color:#777;text-align:center">Нет добавленных датчиков</p>';
    
    let rh=''; d.relays.forEach((r,i)=>{rh+=`<div class="sensor-row"><span>${r.name} (${r.pin})</span><button class="nav-btn" onclick='delRelay(${i})' style="padding:4px 10px;font-size:0.8em">✖</button></div>`});
    document.getElementById('relayList').innerHTML=rh||'<p style="color:#777;text-align:center">Нет добавленных реле</p>';
    
    let opts='<option value="">Выберите пин</option>'; d.availablePins.forEach(p=>{opts+=`<option value='${p}'>${p}</option>`});
    document.getElementById('newRelayPin').innerHTML=opts;
  });
  fetch('/api/scan').then(r=>r.json()).then(d=>{
    let opts='<option value="">Выберите адрес</option>'; d.forEach(a=>{opts+=`<option value='${a}'>${a}</option>`});
    document.getElementById('newSensorAddr').innerHTML=opts;
  });
}
function addSensor(){let a=document.getElementById('newSensorAddr').value,n=document.getElementById('newSensorName').value;if(!a||!n)return alert('Заполните поля');fetch(`/api/sensor/add?addr=${a}&name=${encodeURIComponent(n)}`).then(()=>loadSettings())}
function delSensor(i){fetch(`/api/sensor/del?i=${i}`).then(()=>loadSettings())}
function addRelay(){let p=document.getElementById('newRelayPin').value,n=document.getElementById('newRelayName').value;if(!p||!n)return alert('Заполните поля');fetch(`/api/relay/add?pin=${p}&name=${encodeURIComponent(n)}`).then(()=>loadSettings())}
function delRelay(i){fetch(`/api/relay/del?i=${i}`).then(()=>loadSettings())}
loadSettings();
</script></body></html>
)rawliteral";

void setupWebServer() {
    httpUpdater.setup(&server, "/update", "admin", "samogon"); 

    server.on("/style.css", []() {
        server.send(200, "text/css; charset=utf-8", FPSTR(MAIN_STYLE));
    });

    server.on("/", []() {
        String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1'>";
        html += "<link rel='stylesheet' href='/style.css'></head><body>";
        html += "<div class='navbar'><a href='/' class='nav-btn active'>Самогон OS</a>";
        html += "<a href='/settings' class='nav-btn'>Настройки</a></div>";
        html += "<div class='container'>";
        
        html += "<div class='card'><h2 class='center-title'>Датчики температуры</h2>";
        for(int i=0; i<sensorCount; i++) {
            String valStr = (currentTemps[i] == -999.0) ? "Ошибка" : String(currentTemps[i], 1) + " °C";
            String cls = (currentTemps[i] == -999.0) ? "sensor-error" : "sensor-val";
            html += "<div class='sensor-row'><span>" + String(currentSensors[i].name) + "</span><span class='" + cls + "'>" + valStr + "</span></div>";
        }
        if(sensorCount==0) html+="<p style='color:#777;text-align:center;padding:10px'>Нет датчиков</p>";
        html += "</div>";

        html += "<div class='card'><h2 class='center-title'>Реле</h2>";
        for(int i=0; i<relayCount; i++) {
            String btnClass = currentRelays[i].state ? "btn-relay on" : "btn-relay";
            html += "<div class='relay-item'><span>" + String(currentRelays[i].name) + "</span>";
            html += "<button class='" + btnClass + "' onclick=\"toggleRelay(" + String(i) + ")\">" + (currentRelays[i].state?"ВКЛ":"ВЫКЛ") + "</button></div>";
        }
        if(relayCount==0) html+="<p style='color:#777;text-align:center;padding:10px'>Нет реле</p>";
        html += "</div></div>";
        
        html += "<div class='footer'>Samogon OS <span>" + String(SAMOGON_OS_VERSION) + "</span> | © 2026</div>";
        html += "<script>function toggleRelay(i){fetch('/api/relay/toggle?i='+i).then(()=>setTimeout(()=>location.reload(),300))}setTimeout(()=>location.reload(),5000)</script></body></html>";
        server.send(200, "text/html; charset=utf-8", html);
    });

    server.on("/settings", []() {
        String page = FPSTR(SETTINGS_PAGE);
        page.replace("%VERSION%", SAMOGON_OS_VERSION);
        server.send(200, "text/html; charset=utf-8", page);
    });

    server.on("/api/relay/toggle", []() {
        if(!server.hasArg("i")){server.send(400);return;}
        int idx=server.arg("i").toInt();
        if(idx>=0 && idx<relayCount){
            currentRelays[idx].state=!currentRelays[idx].state;
            digitalWrite(currentRelays[idx].pin, currentRelays[idx].state);
            storage.saveRelays(currentRelays, relayCount);
        }
        server.send(200);
    });

    server.on("/api/scan", []() {
        String json="["; DeviceAddress addr; int c=0;
        while(sensors.getAddress(addr,c)&&c<MAX_SENSORS){
            if(c>0)json+=","; json+="\"";
            for(int i=0;i<8;i++){char b[3];sprintf(b,"%02X",addr[i]);json+=b;}
            json+="\""; c++;
        }
        json+="]"; server.send(200,"application/json",json);
    });

    server.on("/api/config", []() {
        String json="{\"sensors\":[";
        for(int i=0;i<sensorCount;i++){if(i>0)json+=",";json+="{\"name\":\""+String(currentSensors[i].name)+"\"}";}
        json+="],\"relays\":[";
        for(int i=0;i<relayCount;i++){if(i>0)json+=",";json+="{\"name\":\""+String(currentRelays[i].name)+"\",\"pin\":\""+String(currentRelays[i].pin)+"\"}";}
        json+="],\"availablePins\":[\"D3\",\"D5\",\"D6\",\"D7\"]}";
        server.send(200,"application/json",json);
    });

    server.on("/api/sensor/add", []() {
        String addr=server.arg("addr"),name=server.arg("name");
        if(sensorCount<MAX_SENSORS&&addr.length()==16){
            for(int i=0;i<8;i++)currentSensors[sensorCount].address[i]=strtoul(addr.substring(i*2,i*2+2).c_str(),NULL,16);
            strncpy(currentSensors[sensorCount].name,name.c_str(),19);
            currentSensors[sensorCount].active=true; sensorCount++;
            storage.saveSensors(currentSensors,sensorCount);
        } server.send(200);
    });

    server.on("/api/sensor/del", []() {
        if(!server.hasArg("i")){server.send(400);return;}
        int idx=server.arg("i").toInt();
        if(idx>=0&&idx<sensorCount){for(int j=idx;j<sensorCount-1;j++)currentSensors[j]=currentSensors[j+1];sensorCount--;storage.saveSensors(currentSensors,sensorCount);}
        server.send(200);
    });

    server.on("/api/relay/add", []() {
        String pinStr=server.arg("pin"),name=server.arg("name");
        if(relayCount<MAX_RELAYS&&pinStr.toInt()>0){
            currentRelays[relayCount].pin=pinStr.toInt();
            strncpy(currentRelays[relayCount].name,name.c_str(),19);
            currentRelays[relayCount].active=true; currentRelays[relayCount].state=false;
            pinMode(currentRelays[relayCount].pin,OUTPUT); digitalWrite(currentRelays[relayCount].pin,LOW);
            relayCount++; storage.saveRelays(currentRelays,relayCount);
        } server.send(200);
    });

    server.on("/api/relay/del", []() {
        if(!server.hasArg("i")){server.send(400);return;}
        int idx=server.arg("i").toInt();
        if(idx>=0&&idx<relayCount){for(int j=idx;j<relayCount-1;j++)currentRelays[j]=currentRelays[j+1];relayCount--;storage.saveRelays(currentRelays,relayCount);}
        server.send(200);
    });

    server.begin();
    Serial.println("[Web] HTTP server started");
    Serial.print("[System] Samogon OS "); Serial.println(SAMOGON_OS_VERSION);
}

#endif
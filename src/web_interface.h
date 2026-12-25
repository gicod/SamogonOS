#ifndef WEB_INTERFACE_H
#define WEB_INTERFACE_H

#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <EEPROM.h>
#include "config.h"
#include "storage.h"
#include "sensor_manager.h"
#include "relay_controller.h"
#include "pump_controller.h"
#include "buzzer_controller.h"

#define SAMOGON_OS_VERSION "v0.8.25"

extern ESP8266WebServer server;
extern OneWire oneWire;
extern DallasTemperature sensors;
extern SensorConfig currentSensors[MAX_SENSORS];
extern RelayConfig currentRelays[MAX_RELAYS];
extern PumpConfig currentPump;
extern BuzzerConfig currentBuzzer;
extern ConfigStorage storage;
extern float currentTemps[MAX_SENSORS];
extern SensorManager sensorManager;
extern RelayController relayController;
extern PumpController pumpController;
extern BuzzerController buzzerController;

ESP8266HTTPUpdateServer httpUpdater;

const char MAIN_STYLE[] PROGMEM = R"rawliteral(
<style>
  html, body { background-color: #2d2d2d; color: #e0e0e0; font-family: 'Segoe UI', sans-serif; margin: 0; padding: 0; min-height: 100vh; display: flex; flex-direction: column; }
  
  .navbar { display: flex; justify-content: center; gap: 5px; padding: 10px; max-width: 600px; margin: 0 auto; width: 100%; box-sizing: border-box; }
  .nav-btn { flex: 1; background: #3a3a3a; color: #aaa; border: none; padding: 10px 0; border-radius: 6px; cursor: pointer; font-weight: bold; text-decoration: none; font-size: 0.8em; text-align: center; transition: 0.2s; }
  .nav-btn.active { background: #ff9f43; color: #2d2d2d; }
  .nav-btn:hover:not(.active) { background: #444; color: #fff; }
  
  .container { max-width: 600px; margin: 0 auto; padding: 0 10px 20px 10px; flex: 1; width: 100%; box-sizing: border-box; }
  .grid { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
  
  .widget-card { background: #3a3a3a; border-radius: 10px; padding: 15px; display: flex; flex-direction: column; justify-content: space-between; align-items: center; min-height: 80px; }
  .heater-card, .pump-card { justify-content: flex-start; }
  .widget-name { color: #ffffff; font-size: 0.85em; font-weight: 600; margin-bottom: 8px; text-align: center; opacity: 0.9; }
  .widget-value { font-size: 1.2em; color: #ff9f43; font-weight: bold; text-align: center; }
  .widget-error { color: #e74c3c; font-size: 0.9em; }
  .btn-relay { width: 100%; padding: 8px; border: none; border-radius: 6px; font-weight: bold; cursor: pointer; margin-top: 5px; }
  .btn-off { background: #ffffff; color: #2d2d2d; }
  .btn-on { background: #e74c3c; color: #ffffff; }
  .btn-relay:disabled { background: #555; color: #aaa; cursor: default; }
  .speaker-buttons { display: flex; gap: 6px; width: 100%; }
  .speaker-button { flex: 1; width: auto; min-width: 0; padding: 8px 2px; font-size: 1.2em; }
  .test-temp-controls { display: grid; grid-template-columns: repeat(4, 1fr); gap: 5px; width: 100%; margin-top: 10px; }
  .test-temp-btn { background: #222; color: #ff9f43; border: 1px solid #555; border-radius: 6px; padding: 8px 2px; font-weight: bold; cursor: pointer; }

  /* Метки статуса автоматики на главном экране */
  .auto-labels { display: flex; gap: 5px; margin-bottom: 5px; font-size: 0.7em; font-weight: bold; }
  .lbl-auto-on { color: #ff9f43; }
  .lbl-auto-off { color: #ff9f43; }

  .settings-card { background: #3a3a3a; border-radius: 12px; padding: 20px; margin-bottom: 20px; }
  .config-row { display: flex; gap: 8px; align-items: center; margin-bottom: 12px; padding-bottom: 12px; border-bottom: 1px solid #444; }
  .config-row:last-child { border-bottom: none; }
  .config-label { width: 70px; font-size: 0.85em; color: #fff; font-weight: bold; flex-shrink: 0; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
  
  /* Цвета для заголовков автоматики в настройках */
  .txt-blue { color: #fff; font-weight: bold; }
  .txt-red { color: #fff; font-weight: bold; }

  .scan-btn { flex: 1; min-width: 0; background: #222; color: #ff9f43; border: 1px solid #555; padding: 8px 5px; border-radius: 6px; font-size: 0.7em; cursor: pointer; text-align: center; font-family: monospace; overflow: hidden; white-space: nowrap; }
  .scan-btn.has-addr { color: #ff9f43; border-color: #444; }
  .toggle-switch { position: relative; width: 40px; height: 22px; flex-shrink: 0; }
  .toggle-switch input { opacity: 0; width: 0; height: 0; }
  .slider { position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background-color: #555; transition: .4s; border-radius: 22px; }
  .slider:before { position: absolute; content: ""; height: 16px; width: 16px; left: 3px; bottom: 3px; background-color: white; transition: .4s; border-radius: 50%; }
  input:checked + .slider { background-color: #ff9f43; }
  input:checked + .slider:before { transform: translateX(18px); }
  input:disabled + .slider { background-color: #333; opacity: 0.5; }

  .update-card { background: #3a3a3a; border: 2px dashed #555; border-radius: 12px; padding: 20px; text-align: center; margin-top: 20px; }
  .update-input-file { background: #222; color: #aaa; border: 1px solid #444; padding: 6px; border-radius: 4px; width: 80%; margin-bottom: 10px; }
  .update-btn { background: #ff9f43; color: #2d2d2d; border: none; padding: 8px 20px; border-radius: 6px; font-weight: bold; cursor: pointer; }
  .docs-btn { display: inline-block; background: #222; color: #aaa; border: 1px solid #555; padding: 8px 20px; border-radius: 6px; font-weight: bold; text-decoration: none; }
  .docs-btn:hover { background: #333; color: #fff; }
  .footer { text-align: center; padding: 15px; color: #555; font-size: 0.75em; margin-top: auto; }
  .footer span { color: #ff9f43; }

  .modal { display: none; position: fixed; z-index: 100; left: 0; top: 0; width: 100%; height: 100%; background-color: rgba(0,0,0,0.8); }
  .modal-content { background-color: #3a3a3a; margin: 15% auto; padding: 20px; border: 1px solid #ff9f43; border-radius: 10px; width: 85%; max-width: 400px; text-align: center; }
  .modal-title { color: #ff9f43; margin-bottom: 20px; font-size: 1.1em; font-weight: bold; }
  .addr-list { list-style: none; padding: 0; margin: 0 0 20px 0; max-height: 200px; overflow-y: auto; min-height: 50px; }
  .addr-item { background: #222; margin: 8px 0; padding: 12px; border-radius: 6px; cursor: pointer; color: #fff; border: 1px solid #444; font-family: monospace; font-size: 0.9em; }
  .addr-item:hover { background: #ff9f43; color: #2d2d2d; }
  .close-modal { background: transparent; border: 1px solid #555; color: #aaa; padding: 8px 25px; border-radius: 6px; cursor: pointer; }

  .dev-section { background: #222; border: 1px solid #444; border-radius: 8px; padding: 15px; margin-bottom: 15px; font-family: monospace; font-size: 0.85em; }
  .dev-title { color: #ff9f43; margin-bottom: 10px; font-weight: bold; border-bottom: 1px solid #444; padding-bottom: 5px; }
  .dev-data { color: #aaa; word-break: break-all; white-space: pre-wrap; }
  .btn-danger { background: #e74c3c; color: white; border: none; padding: 12px; width: 100%; border-radius: 6px; font-weight: bold; cursor: pointer; margin-top: 10px; font-size: 1em; }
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
        html += "<div class='navbar'>";
        html += "<a href='/' class='nav-btn active'>Самогон ОС</a>";
        html += "<a href='/settings' class='nav-btn'>Настройки</a>";
        html += "<a href='/debug' class='nav-btn'>Система</a>"; // Изменено
        html += "</div>";
        html += "<div class='container'><div class='grid'>";

        for(int i=0; i<MAX_SENSORS; i++) {
            if(currentSensors[i].enabled) {
                String valStr = (currentTemps[i] == -999.0) ? "---" : String(currentTemps[i], 2) + " °C";
                String cls = (currentTemps[i] == -999.0) ? "widget-error" : "widget-value";
                html += "<div class='widget-card'><div class='widget-name'>" + String(DEFAULT_SENSOR_NAMES[i]) + "</div><div class='" + cls + "'>" + valStr + "</div>";
                if (currentSensors[i].simulated) {
                    html += "<div class='test-temp-controls'>";
                    html += "<button class='test-temp-btn' onclick='adjustTestTemperature(" + String(i) + ",-10)'>-10°</button>";
                    html += "<button class='test-temp-btn' onclick='adjustTestTemperature(" + String(i) + ",-1)'>-1°</button>";
                    html += "<button class='test-temp-btn' onclick='adjustTestTemperature(" + String(i) + ",1)'>+1°</button>";
                    html += "<button class='test-temp-btn' onclick='adjustTestTemperature(" + String(i) + ",10)'>+10°</button>";
                    html += "</div>";
                }
                html += "</div>";
            }
        }

        for(int i=0; i<MAX_RELAYS; i++) {
            if(currentRelays[i].enabled) {
                String btnClass = currentRelays[i].state ? "btn-on" : "btn-off";
                
                html += "<div class='widget-card heater-card'>";
                html += "<div class='widget-name'>" + String(DEFAULT_RELAY_NAMES[i]) + "</div>";
                html += "<div class='widget-value' style='font-size:1.5em;'>" +
                        String(currentRelays[i].powerPercent) + "%</div>";
                
                // Новые текстовые индикаторы
                html += "<div class='auto-labels'>";
                if(currentRelays[i].scenario.autoOn) {
                    html += "<span class='lbl-auto-on'>АвтоВКЛ</span>";
                }
                if(currentRelays[i].scenario.autoOff) {
                    html += "<span class='lbl-auto-off'>АвтоВЫКЛ</span>";
                }
                html += "</div>";
                html += "<button class='btn-relay " + btnClass + "' onclick=\"toggleRelay(" + String(i) + ")\">" + (currentRelays[i].state?"ВКЛ":"ВЫКЛ") + "</button>";
                html += "</div>";
            }
        }

        if (currentPump.enabled) {
            html += "<div class='widget-card pump-card'><div class='widget-name'>" + String(DEFAULT_PUMP_NAME) + "</div>";
            html += "<div class='widget-value' style='font-size:1.5em;'>" +
                    String(currentPump.dutyPercent) + "%</div></div>";
        }

        bool speakerEnabled = false;
        for (int i = 0; i < BUZZER_SCENARIO_COUNT; i++) {
            if (currentBuzzer.scenarios[i].enabled) {
                speakerEnabled = true;
                break;
            }
        }
        if (speakerEnabled) {
            html += "<div class='widget-card'><div class='widget-name'>Динамик</div>";
            html += "<div class='speaker-buttons'>";
            for (int i = 0; i < BUZZER_SCENARIO_COUNT; i++) {
                bool active = buzzerController.isAlarmActive(i);
                html += "<button class='btn-relay speaker-button " +
                        String(active ? "btn-on" : "btn-off") +
                        "' " + String(active ? "" : "disabled") +
                        " title='" + String(BUZZER_SCENARIO_NAMES[i]) +
                        "' aria-label='" + String(BUZZER_SCENARIO_NAMES[i]) +
                        "' onclick='acknowledgeBuzzer(" + String(i) + ")'>" +
                        String(BUZZER_SCENARIO_NAMES[i]) + "</button>";
            }
            html += "</div>";
            html += "</div>";
        }

        html += "</div>";
        bool hasAny = false;
        for (int i = 0; i < MAX_SENSORS; i++) {
            if (currentSensors[i].enabled) hasAny = true;
        }
        for (int i = 0; i < MAX_RELAYS; i++) {
            if (currentRelays[i].enabled) hasAny = true;
        }
        if (currentPump.enabled) hasAny = true;
        if (speakerEnabled) hasAny = true;
        if (!hasAny) {
            html += "<p style='text-align:center; color:#777; margin-top:50px;'>Нет активных устройств.</p>";
        }
        
        html += "</div><div class='footer'>&copy; 2026 Samogon OS <span>" + String(SAMOGON_OS_VERSION) + "</span></div>";
        html += "<script>function toggleRelay(i){fetch('/api/relay/toggle?i='+i).then(()=>setTimeout(()=>location.reload(),200))}function acknowledgeBuzzer(i){fetch('/api/buzzer/ack?i='+i,{method:'POST'}).then(()=>location.reload())}function adjustTestTemperature(i,delta){fetch('/api/test-temperature?i='+i+'&delta='+delta,{method:'POST'}).then(r=>{if(r.ok)location.reload();else alert('Не удалось изменить температуру')})}setTimeout(()=>location.reload(),5000)</script></body></html>";
        server.send(200, "text/html; charset=utf-8", html);
    });

    // --- СТРАНИЦА НАСТРОЕК ---
    server.on("/settings", []() {
        String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1'>";
        html += "<link rel='stylesheet' href='/style.css'></head><body>";
        
        // Навигация
        html += "<div class='navbar'>";
        html += "<a href='/' class='nav-btn'>Самогон ОС</a>";
        html += "<a href='/settings' class='nav-btn active'>Настройки</a>";
        html += "<a href='/debug' class='nav-btn'>Система</a>";
        html += "</div>";
        
        html += "<div class='container'>";

        // ==========================================
        // 1. КАРТОЧКА ДАТЧИКОВ
        // ==========================================
        html += "<div class='settings-card'>";
        
        for(int i=0; i<MAX_SENSORS; i++) {
            if (i == TEST_SENSOR_INDEX) {
                bool hasAddr = false;
                for (int b = 0; b < 8; b++) {
                    if (currentSensors[i].address[b] != 0) hasAddr = true;
                }
                String address = sensorManager.addressToString(i);
                String addrDisplay = hasAddr ? address : String("Случайный адрес");
                String storedAddress = hasAddr ? address : String("");
                String checked = currentSensors[i].enabled ? "checked" : "";
                String disabled = hasAddr ? "" : "disabled";
                String btnClass = hasAddr ? "scan-btn has-addr" : "scan-btn";
                html += "<div class='config-row'>";
                html += "<span class='config-label'>" + String(DEFAULT_SENSOR_NAMES[i]) + "</span>";
                html += "<button class='" + btnClass + "' id='s_btn_" + String(i) +
                        "' data-simulated='true' onclick='openScanModal(" + String(i) +
                        ")'>" + addrDisplay + "</button>";
                html += "<input type='hidden' id='s_addr_" + String(i) + "' value='" +
                        storedAddress + "'>";
                html += "<label class='toggle-switch'><input type='checkbox' id='s_en_" +
                        String(i) + "' " + checked + " " + disabled +
                        " onchange='saveSensor(" + String(i) +
                        ")'><span class='slider'></span></label>";
                html += "</div>";
                continue;
            }
            bool hasAddr = false;
            String addrDisplay = "Сканировать";
            
            // Проверка адреса
            for(int b=0; b<8; b++) if(currentSensors[i].address[b] != 0) hasAddr = true;
            
            if(hasAddr) {
                addrDisplay = "";
                for(int b=0; b<8; b++) { char buf[3]; sprintf(buf, "%02X", currentSensors[i].address[b]); addrDisplay += buf; }
            }
            if (currentSensors[i].simulated) {
                addrDisplay = "Тестирование";
            }

            String checked = currentSensors[i].enabled ? "checked" : "";
            String disabled = hasAddr ? "" : "disabled";
            String btnClass = hasAddr ? "scan-btn has-addr" : "scan-btn";
            
            html += "<div class='config-row'>";
            html += "<span class='config-label'>" + String(DEFAULT_SENSOR_NAMES[i]) + "</span>";
            
            // Кнопка сканирования (адрес)
            html += "<button class='" + btnClass + "' id='s_btn_" + String(i) +
                    "' data-simulated='" + String(currentSensors[i].simulated ? "true" : "false") +
                    "' onclick='openScanModal(" + String(i) + ")'>" + addrDisplay + "</button>";
            
            // Скрытое поле
            html += "<input type='hidden' id='s_addr_" + String(i) + "' value=''>";
            
            // Тумблер (справа)
            html += "<label class='toggle-switch'><input type='checkbox' id='s_en_" + String(i) + "' " + checked + " " + disabled + " onchange='saveSensor("+String(i)+")'><span class='slider'></span></label>";
            html += "</div>";
        }
        html += "</div>"; // Конец карточки датчиков

        html += "<div class='settings-card'>";
        html += "<div style='color:#fff; font-size:1em; font-weight:bold; text-align:left; margin-bottom:8px;'>Динамик</div>";
        for (int i = 0; i < BUZZER_SCENARIO_COUNT; i++) {
            BuzzerScenarioConfig &scenario = currentBuzzer.scenarios[i];
            html += "<div style='padding:10px 0; border-bottom:1px solid #444;'>";
            html += "<div class='config-row' style='justify-content:center; margin-bottom:8px; padding-bottom:8px;'>";
            html += "<span style='color:#fff; font-size:0.85em; font-weight:bold;'>" +
                    String(BUZZER_SCENARIO_NAMES[i]) + ", если 🌡️ выше</span>";
            html += "</div>";

            html += "<div style='display:flex; align-items:center; gap:8px;'>";
            html += "<select id='bz_sensor_" + String(i) +
                    "' style='flex:1; min-width:0; padding:8px; background:#222; color:#ff9f43; border:1px solid #555; border-radius:6px;' onchange='saveBuzzer(" +
                    String(i) + ")'>";
            html += "<option value='-1'>- Выбрать датчик -</option>";
            for (int sensorIndex = 0; sensorIndex < MAX_SENSORS; sensorIndex++) {
                if (currentSensors[sensorIndex].enabled) {
                    String selected = scenario.sensorIndex == sensorIndex ? "selected" : "";
                    html += "<option value='" + String(sensorIndex) + "' " + selected + ">" +
                            String(SENSOR_SELECTION_NAMES[sensorIndex]) + "</option>";
                }
            }
            html += "</select>";
            html += "<input type='number' id='bz_threshold_" + String(i) +
                    "' value='" + String(scenario.threshold, 1) +
                    "' step='0.5' min='-55' max='125' required aria-label='Температура срабатывания' style='width:82px; box-sizing:border-box; padding:8px 4px; text-align:center; background:#222; color:#ff9f43; border:1px solid #555; border-radius:6px;' onchange='saveBuzzer(" +
                    String(i) + ")'>";
            html += "<label class='toggle-switch'><input type='checkbox' id='bz_en_" +
                    String(i) + "' " + String(scenario.enabled ? "checked" : "") +
                    " onchange='saveBuzzer(" + String(i) + ")'><span class='slider'></span></label>";
            html += "</div>";

            html += "<div style='color:#aaa; font-size:0.75em; margin-top:6px;'>";
            if (i == 2) {
                html += "Срабатывает каждый раз при выполнении условия.";
            } else {
                html += "Срабатывает один раз при выполнении условия.";
            }
            html += "</div></div>";
        }
        html += "</div>";

        html += "<div class='settings-card'>";
        html += "<div class='config-row' style='display:grid; grid-template-columns:1fr auto 1fr; align-items:center;'>";
        html += "<span style='color:#fff; font-size:1em;'>" + String(DEFAULT_PUMP_NAME) + "</span>";
        html += "<span id='pump_duty_label' style='color:#ff9f43; font-weight:bold; text-align:center;'>" +
                String(currentPump.dutyPercent) + "%</span>";
        html += "<label class='toggle-switch' style='justify-self:end;'><input type='checkbox' id='pump_enabled' " +
                String(currentPump.enabled ? "checked" : "") +
                " onchange='savePump()'><span class='slider'></span></label>";
        html += "</div>";
        html += "<input type='range' id='pump_duty' min='0' max='100' step='1' value='" +
                String(currentPump.dutyPercent) +
                "' style='width:100%; accent-color:#ff9f43;' oninput='updatePumpDuty(this.value)' onchange='savePump()'>";
        html += "</div>";


        // ==========================================
        // 2. КАРТОЧКА РЕЛЕ И АВТОМАТИКИ
        // ==========================================
        html += "<div class='settings-card'>";
        
        // --- Основная строка реле ---
        String rChecked = currentRelays[0].enabled ? "checked" : "";
        html += "<div class='config-row' style='display:grid; grid-template-columns:1fr auto 1fr; align-items:center;'>";
        html += "<span style='color:#fff; font-size:1em;'>" + String(DEFAULT_RELAY_NAMES[0]) + "</span>";
        html += "<span id='heater_power_label' style='color:#ff9f43; font-weight:bold; text-align:center;'>" +
                String(currentRelays[0].powerPercent) + "%</span>";
        html += "<label class='toggle-switch' style='justify-self:end;'><input type='checkbox' id='r_en_0' " +
                rChecked + " onchange='saveRelay(0)'><span class='slider'></span></label>";
        html += "</div>";
        html += "<input type='range' id='heater_power' min='0' max='100' step='1' value='" +
                String(currentRelays[0].powerPercent) +
                "' style='width:100%; accent-color:#ff9f43;' oninput='updateHeaterPower(this.value)' onchange='saveHeaterPower()'>";

        // Получаем ссылку на сценарий для удобства
        RelayConfig::Scenario &sc = currentRelays[0].scenario;

        // --- БЛОК АВТО-ВКЛ ---
        
        // 1. Заголовок по центру
        html += "<div style='text-align:center; margin-top:15px;'>";
        html += "<span class='txt-blue' style='font-size:0.9em; font-weight:bold;'>АвтоВКЛ, если 🌡️ ниже</span>";
        html += "</div>";
        
        // 2. Строка управления: Датчик | Температура | Тумблер
        String aonChecked = sc.autoOn ? "checked" : "";
        html += "<div style='display:flex; align-items:center; gap:8px; margin-top:8px; margin-bottom:15px;'>";
        
        // Выбор датчика (растягивается)
        html += "<select id='sc_son' class='setting-input' style='flex:1; min-width:0; padding:8px; background:#222; color:#ff9f43; border:1px solid #555; border-radius:6px;' onchange='saveScenario()'>";
        html += "<option value='-1'>- Выбрать датчик -</option>";
        for(int s=0; s<MAX_SENSORS; s++) {
            if(currentSensors[s].enabled) {
                String sel = (sc.sensorOnIdx == s) ? "selected" : "";
                html += "<option value='" + String(s) + "' " + sel + ">" + String(SENSOR_SELECTION_NAMES[s]) + "</option>";
            }
        }
        html += "</select>";
        
        // Температура (фиксированная ширина)
        html += "<input type='number' id='sc_ton' class='setting-input' style='width:65px; box-sizing:border-box; padding:8px 4px; text-align:center; background:#222; color:#ff9f43; border:1px solid #555; border-radius:6px;' value='" + String(sc.tempOn, 1) + "' step='0.5' onchange='saveScenario()' placeholder='°C'>";
        
        // Тумблер (справа)
        html += "<label class='toggle-switch'><input type='checkbox' id='sc_aon' " + aonChecked + " onchange='saveScenario()'><span class='slider'></span></label>";
        
        html += "</div>";

        // --- БЛОК АВТО-ВЫКЛ ---
        // 1. Заголовок по центру
        html += "<div style='text-align:center; margin-top:5px; padding-top:10px; border-top:1px solid #444;'>";
        html += "<span class='txt-red' style='font-size:0.9em; font-weight:bold;'>АвтоВЫКЛ, если 🌡️ выше</span>";
        html += "</div>";
        
        // 2. Строка управления: Датчик | Температура | Тумблер
        String aofChecked = sc.autoOff ? "checked" : "";
        html += "<div style='display:flex; align-items:center; gap:8px; margin-top:8px;'>";
        
        // Выбор датчика
        html += "<select id='sc_sof' class='setting-input' style='flex:1; min-width:0; padding:8px; background:#222; color:#ff9f43; border:1px solid #555; border-radius:6px;' onchange='saveScenario()'>";
        html += "<option value='-1'>- Выбрать датчик -</option>";
        for(int s=0; s<MAX_SENSORS; s++) {
            if(currentSensors[s].enabled) {
                String sel = (sc.sensorOffIdx == s) ? "selected" : "";
                html += "<option value='" + String(s) + "' " + sel + ">" + String(SENSOR_SELECTION_NAMES[s]) + "</option>";
            }
        }
        html += "</select>";
        
        // Температура (фиксированная ширина)
        html += "<input type='number' id='sc_tof' class='setting-input' style='width:65px; box-sizing:border-box; padding:8px 4px; text-align:center; background:#222; color:#ff9f43; border:1px solid #555; border-radius:6px;' value='" + String(sc.tempOff, 1) + "' step='0.5' onchange='saveScenario()' placeholder='°C'>";
        
        // Тумблер (справа)
        html += "<label class='toggle-switch'><input type='checkbox' id='sc_aof' " + aofChecked + " onchange='saveScenario()'><span class='slider'></span></label>";
        
        html += "</div>";
        html += "</div>"; // Конец карточки реле

        // ==========================================
        // 3. ОБНОВЛЕНИЕ ПРОШИВКИ
        // ==========================================
        html += "<div class='update-card'>";
        html += "<form method='POST' action='/update' enctype='multipart/form-data'>";
        html += "<input type='file' name='update' accept='.bin' required class='update-input-file'><br>";
        html += "<button type='submit' class='update-btn'>Обновить ПО</button>";
        html += "</form></div>";

        html += "<div class='footer'>&copy; 2026 Samogon OS <span>" + String(SAMOGON_OS_VERSION) + "</span></div>";

        // ==========================================
        // МОДАЛЬНОЕ ОКНО И СКРИПТЫ
        // ==========================================
        html += "<div id='scanModal' class='modal'><div class='modal-content'>";
        html += "<div class='modal-title'>Поиск датчиков</div>";
        html += "<ul class='addr-list' id='addrList'></ul>";
        html += "<button class='close-modal' onclick='closeScanModal()'>Закрыть</button>";
        html += "</div></div>";

        html += "<script>";
        // Переменные
        html += "let scanInterval=null,currentSensorIdx=-1,foundAddresses=new Set();";
        
        // Сканирование
        html += "function openScanModal(idx){currentSensorIdx=idx;foundAddresses.clear();if(scanInterval){clearInterval(scanInterval);scanInterval=null}let list=document.getElementById('addrList');list.innerHTML='';let testOption=document.createElement('li');testOption.className='addr-item';testOption.innerText='Тестирование';testOption.onclick=selectTestMode;list.appendChild(testOption);let resetOption=document.createElement('li');resetOption.className='addr-item';resetOption.innerText='Сбросить датчик';resetOption.onclick=selectResetSensor;list.appendChild(resetOption);document.getElementById('scanModal').style.display='block';if(idx<" +
                String(PHYSICAL_SENSOR_COUNT) + "){scanInterval=setInterval(()=>{fetch('/api/scan').then(r=>r.json()).then(d=>{d.forEach(addr=>{if(!foundAddresses.has(addr)){foundAddresses.add(addr);let li=document.createElement('li');li.className='addr-item';li.innerText=addr;li.onclick=function(){selectAddress(addr)};list.appendChild(li)}})})},300)}}";
        
        // Выбор адреса
        html += "function selectAddress(addr){if(currentSensorIdx===-1)return;document.getElementById('s_addr_'+currentSensorIdx).value=addr;let btn=document.getElementById('s_btn_'+currentSensorIdx);btn.innerText=addr;btn.dataset.simulated='false';btn.classList.add('has-addr');let chk=document.getElementById('s_en_'+currentSensorIdx);chk.disabled=false;saveSensor(currentSensorIdx);closeScanModal()}";
        
        // Сброс
        html += "function selectTestMode(){if(currentSensorIdx>=0)activateTestMode(currentSensorIdx,true)}";
        html += "function selectResetSensor(){if(currentSensorIdx>=0)resetSensor(currentSensorIdx,true)}";
        html += "function activateTestMode(idx,closeModal){fetch('/api/sensor/test',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({i:idx})}).then(r=>{if(!r.ok)throw new Error('test mode activation failed');return r.text()}).then(addr=>{document.getElementById('s_addr_'+idx).value=addr;let btn=document.getElementById('s_btn_'+idx);btn.innerText=idx===" +
                String(TEST_SENSOR_INDEX) + "?addr:'Тестирование';btn.dataset.simulated='true';btn.classList.add('has-addr');let chk=document.getElementById('s_en_'+idx);chk.disabled=false;chk.checked=true;if(closeModal)closeScanModal()}).catch(()=>alert('Не удалось включить тестовый режим датчика'))}";

        html += "function resetSensor(idx,closeModal){if(!confirm('Сбросить датчик?'))return;document.getElementById('s_addr_'+idx).value='';let btn=document.getElementById('s_btn_'+idx);btn.innerText=idx===" +
                String(TEST_SENSOR_INDEX) + "?'Случайный адрес':'Сканировать';btn.dataset.simulated=idx===" +
                String(TEST_SENSOR_INDEX) + "?'true':'false';btn.classList.remove('has-addr');let chk=document.getElementById('s_en_'+idx);chk.checked=false;chk.disabled=true;saveSensor(idx);if(closeModal)closeScanModal()}";
        
        // Закрытие модалки
        html += "function closeScanModal(){if(scanInterval){clearInterval(scanInterval);scanInterval=null}document.getElementById('scanModal').style.display='none';currentSensorIdx=-1}";
        
        // Сохранение датчика
        html += "function saveSensor(i){let btn=document.getElementById('s_btn_'+i);fetch('/api/sensor/update',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({a:document.getElementById('s_addr_'+i).value,e:document.getElementById('s_en_'+i).checked,i:i,m:btn.dataset.simulated==='true'})})}";
        
        // Сохранение реле
        html += "function saveRelay(i){fetch('/api/relay/update',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({e:document.getElementById('r_en_'+i).checked,i:i})})}";

        html += "function saveBuzzer(i){let sensor=parseInt(document.getElementById('bz_sensor_'+i).value);let enabled=document.getElementById('bz_en_'+i).checked;if(enabled&&sensor<0){alert('Для сценария динамика выберите датчик');document.getElementById('bz_en_'+i).checked=false;enabled=false}fetch('/api/buzzer/scenario',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({i:i,e:enabled,s:sensor,t:parseFloat(document.getElementById('bz_threshold_'+i).value)})})}";

        html += "function updatePumpDuty(value){document.getElementById('pump_duty_label').innerText=parseInt(value)+'%'}";
        html += "function savePump(){fetch('/api/pump/update',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({e:document.getElementById('pump_enabled').checked,pct:parseInt(document.getElementById('pump_duty').value)})})}";
        html += "updatePumpDuty(document.getElementById('pump_duty').value);";
        html += "function updateHeaterPower(value){document.getElementById('heater_power_label').innerText=parseInt(value)+'%'}";
        html += "function saveHeaterPower(){fetch('/api/relay/power',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({i:0,pct:parseInt(document.getElementById('heater_power').value)})})}";
        
        // Сохранение сценария        
        html += "function saveScenario(){";
        
        // Получаем значения
        html += "let aon = document.getElementById('sc_aon').checked;";
        html += "let son = parseInt(document.getElementById('sc_son').value);";
        html += "let aof = document.getElementById('sc_aof').checked;";
        html += "let sof = parseInt(document.getElementById('sc_sof').value);";
        
        // Проверка Авто-ВКЛ
        html += "if(aon && son === -1){";
        html += "alert('Для Авто-ВКЛ необходимо выбрать датчик!');";
        html += "document.getElementById('sc_aon').checked = false;"; // Отключаем тумблер
        html += "aon = false;";
        html += "}";
        
        // Проверка Авто-ВЫКЛ
        html += "if(aof && sof === -1){";
        html += "alert('Для Авто-ВЫКЛ необходимо выбрать датчик!');";
        html += "document.getElementById('sc_aof').checked = false;"; // Отключаем тумблер
        html += "aof = false;";
        html += "}";
        
        // Формируем и отправляем данные
        html += "let data={i:0,";
        html += "aon:aon,";
        html += "son:son,";
        html += "ton:parseFloat(document.getElementById('sc_ton').value),";
        html += "aof:aof,";
        html += "sof:sof,";
        html += "tof:parseFloat(document.getElementById('sc_tof').value)};";
        
        html += "fetch('/api/relay/scenario',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)})}";
        
        // Загрузка сохраненных адресов при старте
        html += "function loadSavedAddrs(){fetch('/api/get_addrs').then(r=>r.json()).then(saved=>{for(let i=0;i<" + String(PHYSICAL_SENSOR_COUNT) + ";i++){if(saved[i]){document.getElementById('s_addr_'+i).value=saved[i];let btn=document.getElementById('s_btn_'+i);if(btn.dataset.simulated!=='true')btn.innerText=saved[i];btn.classList.add('has-addr')}}})}";
        
        html += "loadSavedAddrs();";
        html += "</script></body></html>";
        
        server.send(200, "text/html; charset=utf-8", html);
    });

    // --- СТРАНИЦА DEBUG (ОТЛАДКА) ---
    server.on("/debug", []() { // Маршрут изменен на /debug
        String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1'>";
        html += "<link rel='stylesheet' href='/style.css'></head><body>";
        
        html += "<div class='navbar'>";
        html += "<a href='/' class='nav-btn'>Самогон ОС</a>";
        html += "<a href='/settings' class='nav-btn'>Настройки</a>";
        html += "<a href='/debug' class='nav-btn active'>Система</a>"; // Активная кнопка, обычный цвет
        html += "</div>";
        
        html += "<div class='container'>";
        html += "<div class='dev-section'>";
        html += "<div class='dev-title'>SYSTEM INFO</div>";
        html += "<div class='dev-data' style='line-height: 1.6;'>";
        for(int i = 0; i < DEBUG_INFO_COUNT; i++) {
            html += String(DEBUG_INFO[i]) + "<br>";
        }
        html += "</div></div>";

        html += "<p style='text-align:center; margin:0 0 15px;'>";
        html += "<a href='https://github.com/gicod/SamogonOS/blob/main/readme.md' target='_blank' rel='noopener noreferrer' class='docs-btn'>Документация (GitHub)</a>";
        html += "</p>";

        html += "<div class='dev-section'>";
        html += "<div class='dev-title'>CONFIG.JSON (ФОРМАТИРОВАННЫЙ)</div>";
        html += "<div id='prettyConfig' class='dev-data'></div>";
        html += "</div>";

        html += "<div class='dev-section'>";
        html += "<div class='dev-title'>FILE: /config.json</div>";
        html += "<div id='rawConfig' class='dev-data'>";
        html += storage.getRawContent();
        html += "</div></div>";

        // 3. Кнопка очистки
        html += "<div class='dev-section' style='border-color: #e74c3c;'>";
        html += "<div class='dev-title' style='color: #e74c3c; border-color: #e74c3c;'>DANGER ZONE</div>";
        html += "<p style='color:#aaa; font-size:0.9em; margin-bottom:10px;'>Удалить config.json и сбросить настройки.</p>";
        html += "<button class='btn-danger' onclick='clearConfig()'>СТЕРЕТЬ НАСТРОЙКИ</button>";
        html += "<button class='btn-danger' onclick='rebootDevice()'>ПЕРЕЗАГРУЗИТЬ УСТРОЙСТВО</button>";
        html += "</div>";

        html += "<div class='footer'>&copy; 2026 Samogon OS <span>" + String(SAMOGON_OS_VERSION) + "</span></div>";
        html += "<script>";
        html += "const rawConfig=document.getElementById('rawConfig').textContent;";
        html += "const prettyConfig=document.getElementById('prettyConfig');";
        html += "if(rawConfig.trim()==='File not found'){prettyConfig.textContent='Файл config.json не найден.';}";
        html += "else{try{prettyConfig.textContent=JSON.stringify(JSON.parse(rawConfig),null,2);}";
        html += "catch(error){prettyConfig.textContent='Не удалось разобрать config.json: '+error.message;}}";
        html += "function clearConfig(){if(confirm('Удалить файл настроек?')){fetch('/api/config/clear').then(()=>{alert('Файл удален. Перезагрузка...');setTimeout(()=>location.href='/',2000)})}}";
        html += "function rebootDevice(){if(confirm('Перезагрузить устройство?')){fetch('/api/reboot',{method:'POST'}).then(response=>{if(!response.ok)throw new Error('HTTP '+response.status);alert('Команда отправлена. Устройство перезагружается.')}).catch(()=>alert('Не удалось подтвердить команду. Проверьте подключение к устройству.'))}}";
        html += "</script>";
        html += "</body></html>";
        server.send(200, "text/html; charset=utf-8", html);
    });

    // --- API: Очистка конфигурации ---
    server.on("/api/config/clear", []() {
        storage.clearConfig(); 
        
        for(int i=0; i<MAX_SENSORS; i++) {
            sensorManager.reset(i);
        }
        for(int i=0; i<MAX_RELAYS; i++) {
            relayController.setEnabled(i, false);
        }
        pumpController.setEnabled(false);
        pumpController.setDutyPercent(50);
        buzzerController.reset();
        
        server.send(200, "text/plain", "OK");
        delay(500);
        ESP.restart();
    });

    // --- API: Перезагрузка устройства ---
    server.on("/api/reboot", HTTP_POST, []() {
        server.send(200, "text/plain", "Restarting");
        delay(500);
        ESP.restart();
    });

    // --- API ---
    server.on("/api/scan", []() {
        server.send(200, "application/json", sensorManager.buildScanJson());
    });

    server.on("/api/get_addrs", []() {
        String json="[";
        for(int i=0; i<PHYSICAL_SENSOR_COUNT; i++) {
            if(i>0) json += ",";
            String addr = sensorManager.addressToString(i);
            bool hasAddr = addr != "0000000000000000";
            if(hasAddr) json += "\"" + addr + "\"";
            else json += "null";
        }
        json+="]"; server.send(200, "application/json", json);
    });

    // --- API: Сохранение датчика ---
    server.on("/api/sensor/update", HTTP_POST, []() {
        if (server.hasArg("plain")) {
            StaticJsonDocument<256> doc;
            DeserializationError error = deserializeJson(doc, server.arg("plain"));
            if (error || !doc["i"].is<int>() || !doc["e"].is<bool>() ||
                !doc["a"].is<const char*>() || !doc["m"].is<bool>()) {
                server.send(400, "text/plain", "Invalid JSON");
                return;
            }
            int idx = doc["i"];
            if(idx >= 0 && idx < MAX_SENSORS) {
                String addr = doc["a"];
                bool addressValid = sensorManager.setAddress(idx, addr);
                sensorManager.setEnabled(idx, addressValid && doc["e"].as<bool>());
                sensorManager.setSimulated(idx, doc["m"].as<bool>());
                // Сохраняем ВЕСЬ конфиг в файл
                storage.saveConfig(currentSensors, currentRelays, currentPump, currentBuzzer);
            } else {
                server.send(400, "text/plain", "Invalid sensor index");
                return;
            }
        }
        server.send(200);
    });

    server.on("/api/sensor/test", HTTP_POST, []() {
        if (!server.hasArg("plain")) {
            server.send(400, "text/plain", "Missing JSON body");
            return;
        }

        StaticJsonDocument<64> doc;
        DeserializationError error = deserializeJson(doc, server.arg("plain"));
        if (error || !doc["i"].is<int>()) {
            server.send(400, "text/plain", "Invalid JSON");
            return;
        }

        int index = doc["i"];
        if (index < 0 || index >= MAX_SENSORS) {
            server.send(400, "text/plain", "Invalid sensor index");
            return;
        }

        SensorConfig &testSensor = currentSensors[index];
        testSensor.address[0] = 0x28;
        for (int b = 1; b < 8; b++) {
            testSensor.address[b] = static_cast<byte>(ESP.random() & 0xFF);
        }
        testSensor.enabled = true;
        sensorManager.setSimulated(index, true);
        currentTemps[index] = testSensor.simulatedTemperature;
        relayController.process(currentSensors, currentTemps);
        buzzerController.process();
        storage.saveConfig(currentSensors, currentRelays, currentPump, currentBuzzer);
        server.send(200, "text/plain", sensorManager.addressToString(index));
    });

    server.on("/api/test-temperature", HTTP_POST, []() {
        if (!server.hasArg("i") || !server.hasArg("delta")) {
            server.send(400, "text/plain", "Missing sensor index or temperature delta");
            return;
        }

        int index = server.arg("i").toInt();
        int delta = server.arg("delta").toInt();
        if (index < 0 || index >= MAX_SENSORS ||
            !currentSensors[index].enabled || !currentSensors[index].simulated ||
            (delta != -10 && delta != -1 && delta != 1 && delta != 10)) {
            server.send(400, "text/plain", "Invalid temperature delta");
            return;
        }

        SensorConfig &testSensor = currentSensors[index];
        float previousTemperature = testSensor.simulatedTemperature;
        testSensor.simulatedTemperature = constrain(
            testSensor.simulatedTemperature + delta, -55.0f, 125.0f);
        currentTemps[index] = testSensor.simulatedTemperature;
        if (testSensor.simulatedTemperature != previousTemperature) {
            relayController.process(currentSensors, currentTemps);
            buzzerController.process();
            storage.saveConfig(currentSensors, currentRelays, currentPump, currentBuzzer);
        }
        server.send(200, "text/plain", "OK");
    });

    // --- API: Сохранение реле ---
    server.on("/api/relay/update", HTTP_POST, []() {
        if (server.hasArg("plain")) {
            StaticJsonDocument<128> doc;
            DeserializationError error = deserializeJson(doc, server.arg("plain"));
            if (error || !doc["i"].is<int>() || !doc["e"].is<bool>()) {
                server.send(400, "text/plain", "Invalid JSON");
                return;
            }
            int idx = doc["i"];
            if(idx >= 0 && idx < MAX_RELAYS) {
                bool newState = doc["e"];
                if(relayController.setEnabled(idx, newState)) {
                    // Сохраняем ВЕСЬ конфиг в файл
                    storage.saveConfig(currentSensors, currentRelays, currentPump, currentBuzzer);
                }
            } else {
                server.send(400, "text/plain", "Invalid relay index");
                return;
            }
        }
        server.send(200);
    });

    server.on("/api/relay/power", HTTP_POST, []() {
        if (!server.hasArg("plain")) {
            server.send(400, "text/plain", "Missing JSON body");
            return;
        }

        StaticJsonDocument<128> doc;
        DeserializationError error = deserializeJson(doc, server.arg("plain"));
        if (error || !doc["i"].is<int>() || !doc["pct"].is<int>()) {
            server.send(400, "text/plain", "Invalid JSON");
            return;
        }

        int relayIndex = doc["i"];
        int powerPercent = doc["pct"];
        if (relayIndex < 0 || relayIndex >= MAX_RELAYS ||
            powerPercent < 0 || powerPercent > 100) {
            server.send(400, "text/plain", "Invalid heater power");
            return;
        }

        relayController.setPowerPercent(relayIndex, powerPercent);
        storage.saveConfig(currentSensors, currentRelays, currentPump, currentBuzzer);
        server.send(200, "text/plain", "OK");
    });

    server.on("/api/buzzer/scenario", HTTP_POST, []() {
        if (!server.hasArg("plain")) {
            server.send(400, "text/plain", "Missing JSON body");
            return;
        }

        StaticJsonDocument<192> doc;
        DeserializationError error = deserializeJson(doc, server.arg("plain"));
        if (error ||
            !doc["i"].is<int>() ||
            !doc["e"].is<bool>() ||
            !doc["s"].is<int>() ||
            !doc["t"].is<float>()) {
            server.send(400, "text/plain", "Invalid JSON");
            return;
        }

        int scenarioIndex = doc["i"];
        int sensorIndex = doc["s"];
        float threshold = doc["t"];
        bool enabled = doc["e"];

        if (scenarioIndex < 0 || scenarioIndex >= BUZZER_SCENARIO_COUNT ||
            sensorIndex < -1 || sensorIndex >= MAX_SENSORS ||
            threshold < -55.0 || threshold > 125.0 ||
            (enabled && (sensorIndex < 0 || !currentSensors[sensorIndex].enabled))) {
            server.send(400, "text/plain", "Invalid buzzer scenario settings");
            return;
        }

        buzzerController.configure(scenarioIndex, enabled, sensorIndex, threshold);
        storage.saveConfig(currentSensors, currentRelays, currentPump, currentBuzzer);
        server.send(200, "text/plain", "OK");
    });

    server.on("/api/buzzer/ack", HTTP_POST, []() {
        if (!server.hasArg("i")) {
            server.send(400, "text/plain", "Missing scenario index");
            return;
        }

        int scenarioIndex = server.arg("i").toInt();
        if (scenarioIndex < 0 || scenarioIndex >= BUZZER_SCENARIO_COUNT) {
            server.send(400, "text/plain", "Invalid scenario index");
            return;
        }

        if (!buzzerController.acknowledge(scenarioIndex)) {
            server.send(409, "text/plain", "No active alarm for this scenario");
            return;
        }
        server.send(200, "text/plain", "OK");
    });

    server.on("/api/pump/update", HTTP_POST, []() {
        if (!server.hasArg("plain")) {
            server.send(400, "text/plain", "Missing JSON body");
            return;
        }

        StaticJsonDocument<128> doc;
        DeserializationError error = deserializeJson(doc, server.arg("plain"));
        if (error || !doc["e"].is<bool>() || !doc["pct"].is<int>()) {
            server.send(400, "text/plain", "Invalid JSON");
            return;
        }

        int dutyPercent = doc["pct"];
        if (dutyPercent < 0 || dutyPercent > 100) {
            server.send(400, "text/plain", "Pump percentage must be between 0 and 100");
            return;
        }

        pumpController.setDutyPercent(dutyPercent);
        pumpController.setEnabled(doc["e"].as<bool>());
        storage.saveConfig(currentSensors, currentRelays, currentPump, currentBuzzer);
        server.send(200, "text/plain", "OK");
    });
    
    // --- API: Переключение реле (тоже сохраняем состояние) ---
    server.on("/api/relay/toggle", []() {
        if(!server.hasArg("i")){server.send(400);return;}
        int idx=server.arg("i").toInt();
        if(idx>=0 && idx<MAX_RELAYS && currentRelays[idx].enabled){
            if(relayController.toggle(idx)) {
                storage.saveConfig(currentSensors, currentRelays, currentPump, currentBuzzer); // Сохраняем состояние ВКЛ/ВЫКЛ
            }
        }
        server.send(200);
    });  

    // API: Сохранение сценария реле
    server.on("/api/relay/scenario", HTTP_POST, []() {
        if (server.hasArg("plain")) {
            StaticJsonDocument<512> doc;
            DeserializationError error = deserializeJson(doc, server.arg("plain"));
            if (error ||
                !doc["i"].is<int>() ||
                !doc["aon"].is<bool>() ||
                !doc["son"].is<int>() ||
                !doc["ton"].is<float>() ||
                !doc["aof"].is<bool>() ||
                !doc["sof"].is<int>() ||
                !doc["tof"].is<float>()) {
                server.send(400, "text/plain", "Invalid JSON");
                return;
            }
            int idx = doc["i"]; // Индекс реле (всегда 0)
            
            if(idx >= 0 && idx < MAX_RELAYS) {
                // Читаем значения из запроса
                bool reqAutoOn = doc["aon"];
                int reqSensorOn = doc["son"];
                
                bool reqAutoOff = doc["aof"];
                int reqSensorOff = doc["sof"];
                
                // --- ВАЛИДАЦИЯ НА СЕРВЕРЕ ---
                
                // Если хотят включить Авто-ВКЛ, но датчик не выбран (-1) -> запрещаем
                if(reqAutoOn && reqSensorOn == -1) {
                    reqAutoOn = false; 
                }
                
                // Если хотят включить Авто-ВЫКЛ, но датчик не выбран (-1) -> запрещаем
                if(reqAutoOff && reqSensorOff == -1) {
                    reqAutoOff = false;
                }

                relayController.updateScenario(
                    idx,
                    reqAutoOn,
                    reqSensorOn,
                    doc["ton"].as<float>(),
                    reqAutoOff,
                    reqSensorOff,
                    doc["tof"].as<float>());

                storage.saveConfig(currentSensors, currentRelays, currentPump, currentBuzzer);
            }
        }
        server.send(200);
    });
    
    server.begin();
}

#endif
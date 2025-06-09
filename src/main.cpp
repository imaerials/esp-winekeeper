#include <ESP8266WiFi.h>
#include <WiFiManager.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ArduinoJson.h>
#include "config.h"

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

ESP8266WebServer server(WEB_SERVER_PORT);

// Temperature control variables
float targetTemperature = DEFAULT_TARGET_TEMPERATURE;
bool controlEnabled = ENABLE_TEMPERATURE_CONTROL;
bool coolingActive = false;
unsigned long lastControlUpdate = 0;

// Relay control variables
bool relay_state = RELAY_DEFAULT_STATE;
String relay_name = PELTIER_CONTROL_NAME;

// Sensor variables
unsigned long lastSensorRead = 0;

// Function declarations
String getControlStatus();

// Temperature reading with validation
float readTemperature() {
    unsigned long currentTime = millis();
    static float lastValidTemperature = NAN;
    
    // Rate limiting - only read sensor at configured interval
    if (currentTime - lastSensorRead < SENSOR_READ_INTERVAL) {
        return lastValidTemperature;
    }
    
    lastSensorRead = currentTime;
    sensors.requestTemperatures();
    float temperature = sensors.getTempCByIndex(0);
    
    // Validate temperature reading
    if (ENABLE_TEMPERATURE_VALIDATION) {
        if (temperature == DEVICE_DISCONNECTED_C || isnan(temperature)) {
            if (ENABLE_DEBUG_OUTPUT) {
                Serial.println("⚠️  Temperature sensor disconnected or NaN");
            }
            return lastValidTemperature; // Return last valid reading
        }
        
        if (temperature < MIN_VALID_TEMPERATURE || temperature > MAX_VALID_TEMPERATURE) {
            if (ENABLE_DEBUG_OUTPUT) {
                Serial.printf("⚠️  Temperature out of range: %.1f°C\n", temperature);
            }
            return lastValidTemperature; // Return last valid reading
        }
    }
    
    lastValidTemperature = temperature;
    return temperature;
}

// Get temperature status string
String getTemperatureStatus(float temperature) {
    if (isnan(temperature) || temperature == DEVICE_DISCONNECTED_C) {
        return "Error";
    } else if (temperature < TEMP_COLD_THRESHOLD) {
        return "Cold";
    } else if (temperature > TEMP_WARM_THRESHOLD) {
        return "Warm";
    } else {
        return "OK";
    }}

void printSensorDebug() {
    if (!ENABLE_DEBUG_OUTPUT) return;
    
    Serial.print("Found ");
    Serial.print(sensors.getDeviceCount());
    Serial.println(" DS18x20 sensors.");
    DeviceAddress addr;
    for (uint8_t i = 0; i < sensors.getDeviceCount(); i++) {
        if (sensors.getAddress(addr, i)) {
            Serial.print("Sensor ");
            Serial.print(i);
            Serial.print(" address: ");
            for (uint8_t j = 0; j < 8; j++) {
                if (addr[j] < 16) Serial.print("0");
                Serial.print(addr[j], HEX);
            }
            Serial.println();
        } else {
            Serial.print("Could not find address for device ");
            Serial.println(i);
        }
    }
}

// GPIO Control Functions
void initializeGPIO() {
    // Initialize relay pin as output
    pinMode(RELAY_PIN, OUTPUT);
    
    // Set initial state based on config
    if (RELAY_ACTIVE_LOW) {
        digitalWrite(RELAY_PIN, RELAY_DEFAULT_STATE ? LOW : HIGH);
    } else {
        digitalWrite(RELAY_PIN, RELAY_DEFAULT_STATE ? HIGH : LOW);
    }
    
    // Update global state variable
    relay_state = RELAY_DEFAULT_STATE;
    
    if (ENABLE_DEBUG_OUTPUT) {
        Serial.println("GPIO pins initialized");
        Serial.printf("GPIO%d (%s): %s\n", RELAY_PIN, relay_name.c_str(), 
                      relay_state ? "ON" : "OFF");
    }
}

void setRelay(bool state) {
    // Set relay state based on active logic configuration
    if (RELAY_ACTIVE_LOW) {
        digitalWrite(RELAY_PIN, state ? LOW : HIGH);
    } else {
        digitalWrite(RELAY_PIN, state ? HIGH : LOW);
    }
    
    // Update global state variable
    bool previousState = relay_state;
    relay_state = state;
    
    if (ENABLE_DEBUG_OUTPUT) {
        Serial.printf("🔧 GPIO%d (%s): %s -> %s\n", 
                      RELAY_PIN, relay_name.c_str(), 
                      previousState ? "ON" : "OFF", 
                      state ? "ON" : "OFF");
    }
}

void handleRelayControl() {
    if (server.method() != HTTP_POST) {
        server.send(405, "text/plain", "Method Not Allowed");
        return;
    }
    
    // Prevent manual relay control when in automatic mode
    if (controlEnabled) {
        server.send(400, "application/json", "{\"error\":\"Cannot control relay in automatic mode\"}");
        return;
    }
    
    if (!server.hasArg("state")) {
        server.send(400, "application/json", "{\"error\":\"Missing state parameter\"}");
        return;
    }
    
    bool state = server.arg("state") == "1" || server.arg("state").equalsIgnoreCase("true") || server.arg("state").equalsIgnoreCase("on");
    
    // Set relay state
    setRelay(state);
    
    // Return success response
    JsonDocument doc;
    doc["success"] = true;
    doc["pin"] = RELAY_PIN;
    doc["state"] = state;
    doc["name"] = relay_name;
    
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

void handleApiRelay() {
    JsonDocument doc;
    
    // Relay status
    JsonObject relay = doc["relay"].to<JsonObject>();
    relay["pin"] = RELAY_PIN;
    relay["state"] = relay_state;
    relay["name"] = relay_name;
    
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

void handleSetTemperature() {
    if (server.method() != HTTP_POST) {
        server.send(405, "text/plain", "Method Not Allowed");
        return;
    }
    
    if (!server.hasArg("temperature")) {
        server.send(400, "application/json", "{\"error\":\"Missing temperature parameter\"}");
        return;
    }
    
    float newTemp = server.arg("temperature").toFloat();
    
    // Validate temperature range
    if (newTemp < MIN_TARGET_TEMPERATURE || newTemp > MAX_TARGET_TEMPERATURE) {
        JsonDocument doc;
        doc["error"] = "Temperature out of range";
        doc["min"] = MIN_TARGET_TEMPERATURE;
        doc["max"] = MAX_TARGET_TEMPERATURE;
        
        String response;
        serializeJson(doc, response);
        server.send(400, "application/json", response);
        return;
    }
    
    targetTemperature = newTemp;
    
    if (ENABLE_DEBUG_OUTPUT) {
        Serial.printf("🎯 Target temperature set to: %.1f°C\n", targetTemperature);
    }
    
    // Return success response
    JsonDocument doc;
    doc["success"] = true;
    doc["targetTemperature"] = targetTemperature;
    doc["min"] = MIN_TARGET_TEMPERATURE;
    doc["max"] = MAX_TARGET_TEMPERATURE;
    
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

void handleControlMode() {
    if (server.method() != HTTP_POST) {
        server.send(405, "text/plain", "Method Not Allowed");
        return;
    }
    
    if (!server.hasArg("mode")) {
        server.send(400, "application/json", "{\"error\":\"Missing mode parameter\"}");
        return;
    }
    
    String mode = server.arg("mode");
    bool newControlEnabled = (mode == "auto" || mode == "automatic");
    
    if (controlEnabled != newControlEnabled) {
        controlEnabled = newControlEnabled;
        
        if (!controlEnabled) {
            // If switching to manual, turn off cooling
            setRelay(false);
            coolingActive = false;
        }
        
        if (ENABLE_DEBUG_OUTPUT) {
            Serial.printf("🔧 Control mode: %s\n", controlEnabled ? "Automatic" : "Manual");
        }
    }
    
    // Return success response
    JsonDocument doc;
    doc["success"] = true;
    doc["mode"] = controlEnabled ? "automatic" : "manual";
    
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

void handleApiStatus() {
    JsonDocument doc;
    
    float currentTemp = readTemperature();
      // Temperature info
    JsonObject temp = doc["temperature"].to<JsonObject>();
    if (isnan(currentTemp)) {
        temp["current"] = "null";
    } else {
        temp["current"] = currentTemp;
    }
    temp["target"] = targetTemperature;
    temp["min"] = MIN_TARGET_TEMPERATURE;
    temp["max"] = MAX_TARGET_TEMPERATURE;
    temp["status"] = getTemperatureStatus(currentTemp);
    
    // Control info
    JsonObject control = doc["control"].to<JsonObject>();
    control["enabled"] = controlEnabled;
    control["status"] = getControlStatus();
    control["hysteresis"] = TEMPERATURE_HYSTERESIS;
    
    // Relay info
    JsonObject relay = doc["relay"].to<JsonObject>();
    relay["pin"] = RELAY_PIN;
    relay["state"] = relay_state;
    relay["name"] = relay_name;
    
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

void handleRoot() {
    float t = readTemperature();
    String html = R"rawliteral(
    <!DOCTYPE html>
    <html lang='en'>
    <head>
        <meta charset='UTF-8'>
        <meta name='viewport' content='width=device-width, initial-scale=1.0'>
        <title>🍷 Wine Cellar Controller</title>        <style>
            @import url('https://fonts.googleapis.com/css2?family=Playfair+Display:wght@400;500;600;700&family=Inter:wght@300;400;500;600&display=swap');
            
            :root {
                --wine-burgundy: #722F37;
                --wine-dark: #4A1E22;
                --wine-light: #9B4B52;
                --gold-accent: #D4AF37;
                --champagne: #F7E7CE;
                --cork: #8B4513;
                --glass: rgba(255, 255, 255, 0.95);
                --shadow-wine: rgba(114, 47, 55, 0.15);
                --gradient-bg: linear-gradient(135deg, #2C1810 0%, #4A1E22 50%, #722F37 100%);
            }
            
            body { 
                font-family: 'Inter', 'Segoe UI', Arial, sans-serif; 
                background: var(--gradient-bg);
                background-attachment: fixed;
                color: #fff; 
                margin: 0; 
                padding: 0; 
                min-height: 100vh;
                position: relative;
            }
            
            body::before {
                content: '';
                position: fixed;
                top: 0; left: 0; right: 0; bottom: 0;
                background-image: 
                    radial-gradient(circle at 20% 80%, rgba(212, 175, 55, 0.1) 0%, transparent 50%),
                    radial-gradient(circle at 80% 20%, rgba(155, 75, 82, 0.1) 0%, transparent 50%);
                pointer-events: none;
                z-index: -1;
            }
            
            .dashboard { 
                max-width: 680px; 
                margin: 20px auto; 
                background: var(--glass);
                backdrop-filter: blur(20px);
                border: 1px solid rgba(212, 175, 55, 0.2);
                border-radius: 24px; 
                box-shadow: 
                    0 8px 32px var(--shadow-wine),
                    0 0 0 1px rgba(212, 175, 55, 0.1);
                padding: 2.5em 2.5em 2em 2.5em; 
                color: var(--wine-dark);
                position: relative;
                overflow: hidden;
            }
            
            .dashboard::before {
                content: '';
                position: absolute;
                top: 0; left: 0; right: 0;
                height: 4px;
                background: linear-gradient(90deg, var(--wine-burgundy), var(--gold-accent), var(--wine-burgundy));
                border-radius: 24px 24px 0 0;
            }
            
            h1 { 
                font-family: 'Playfair Display', serif;
                color: var(--wine-dark); 
                text-align: center; 
                margin-bottom: 2em; 
                letter-spacing: 1px; 
                font-weight: 600;
                font-size: 2.2em;
                text-shadow: 0 2px 4px rgba(114, 47, 55, 0.1);
                position: relative;
            }
            
            h1::after {
                content: '🍇';
                position: absolute;
                right: -40px;
                top: 50%;
                transform: translateY(-50%);
                font-size: 0.8em;
                opacity: 0.6;
            }
            
            .cards { 
                display: grid; 
                grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
                gap: 1.5em; 
                margin-bottom: 2em; 
            }
            
            .card {
                background: linear-gradient(135deg, rgba(255,255,255,0.9) 0%, rgba(247,231,206,0.8) 100%);
                border: 1px solid rgba(212, 175, 55, 0.3);
                border-radius: 16px; 
                box-shadow: 
                    0 4px 16px rgba(114, 47, 55, 0.1),
                    inset 0 1px 0 rgba(255, 255, 255, 0.5);
                padding: 1.8em 1.5em; 
                display: flex; 
                flex-direction: column; 
                align-items: center; 
                justify-content: center;
                transition: all 0.3s ease;
                position: relative;
                overflow: hidden;
            }
            
            .card::before {
                content: '';
                position: absolute;
                top: 0; left: 0;
                width: 100%;
                height: 2px;
                background: linear-gradient(90deg, transparent, var(--gold-accent), transparent);
                opacity: 0;
                transition: opacity 0.3s ease;
            }
            
            .card:hover {
                transform: translateY(-2px);
                box-shadow: 
                    0 8px 24px rgba(114, 47, 55, 0.15),
                    inset 0 1px 0 rgba(255, 255, 255, 0.7);
            }
            
            .card:hover::before {
                opacity: 1;
            }
            
            .icon { 
                margin-bottom: 0.8em; 
                font-size: 2.5em;
                filter: drop-shadow(0 2px 4px rgba(114, 47, 55, 0.2));
            }
            
            .value { 
                color: var(--wine-burgundy); 
                font-size: 2.4em; 
                font-weight: 700; 
                margin-bottom: 0.3em;
                font-family: 'Inter', sans-serif;
                text-shadow: 0 1px 2px rgba(114, 47, 55, 0.1);
            }
            
            .label { 
                font-weight: 500; 
                color: var(--wine-dark); 
                font-size: 1.1em; 
                margin-bottom: 0.5em;
                text-align: center;
            }
            
            .badge {
                display: inline-block; 
                background: var(--wine-burgundy); 
                color: #fff; 
                border-radius: 20px; 
                padding: 0.4em 1.2em; 
                font-size: 0.9em; 
                font-weight: 600; 
                margin-top: 0.5em;
                box-shadow: 0 2px 8px rgba(114, 47, 55, 0.3);
                text-transform: uppercase;
                letter-spacing: 0.5px;
            }
            
            .badge.cooling { background: linear-gradient(135deg, #1976D2, #42A5F5); }
            .badge.idle { background: linear-gradient(135deg, #388E3C, #66BB6A); }
            .badge.manual { background: linear-gradient(135deg, var(--cork), #A0522D); }
            
            .error { 
                color: #D32F2F; 
                font-weight: bold; 
                text-align: center; 
                margin: 1em 0;
                background: rgba(211, 47, 47, 0.1);
                padding: 1em;
                border-radius: 12px;
                border: 1px solid rgba(211, 47, 47, 0.2);
            }
            
            .info-list { 
                margin: 0 0 2em 0; 
                padding: 1.5em; 
                list-style: none; 
                background: rgba(255, 255, 255, 0.6);
                border-radius: 16px;
                border: 1px solid rgba(212, 175, 55, 0.2);
                backdrop-filter: blur(10px);
            }
            
            .info-list li { 
                margin: 0.8em 0; 
                font-size: 1em; 
                display: flex; 
                align-items: center;
                padding: 0.5em 0;
                border-bottom: 1px solid rgba(212, 175, 55, 0.1);
            }
            
            .info-list li:last-child {
                border-bottom: none;
            }
            
            .info-list .info-label { 
                width: 120px; 
                color: var(--wine-dark); 
                font-weight: 500; 
            }
            
            .info-list .info-value { 
                color: var(--wine-burgundy); 
                font-weight: 600; 
            }
            
            .wifi-icon { 
                margin-right: 0.8em; 
                color: var(--gold-accent);
            }
            
            .control-btn {
                background: linear-gradient(135deg, var(--wine-burgundy), var(--wine-light));
                color: white; 
                border: none; 
                padding: 12px 24px; 
                border-radius: 12px;
                cursor: pointer; 
                font-size: 16px; 
                font-weight: 500;
                margin: 6px; 
                transition: all 0.3s ease;
                box-shadow: 0 4px 12px rgba(114, 47, 55, 0.3);
                text-transform: uppercase;
                letter-spacing: 0.5px;
                border: 1px solid rgba(212, 175, 55, 0.3);
            }
            
            .control-btn:hover { 
                transform: translateY(-2px);
                box-shadow: 0 6px 16px rgba(114, 47, 55, 0.4);
                background: linear-gradient(135deg, var(--wine-light), var(--wine-burgundy));
            }
            
            .control-btn.off { 
                background: linear-gradient(135deg, #D32F2F, #F44336);
            }
            
            .control-btn.off:hover { 
                background: linear-gradient(135deg, #C62828, #D32F2F);
            }
            
            .control-btn.secondary { 
                background: linear-gradient(135deg, var(--cork), #A0522D);
                opacity: 0.8;
            }
            
            .control-btn.secondary:hover { 
                opacity: 1;
                background: linear-gradient(135deg, #A0522D, var(--cork));
            }
            
            .control-section { 
                text-align: center; 
                margin-top: 2em; 
                padding: 2em 1.5em 1em; 
                background: rgba(255, 255, 255, 0.4);
                border-radius: 20px;
                border: 1px solid rgba(212, 175, 55, 0.2);
                backdrop-filter: blur(10px);
            }
            
            .control-section h3 {
                font-family: 'Playfair Display', serif;
                color: var(--wine-dark);
                margin-bottom: 1.5em;
                font-size: 1.5em;
                font-weight: 600;
            }
            
            .temp-control { 
                display: flex; 
                align-items: center; 
                justify-content: center; 
                gap: 12px; 
                margin: 1.5em 0;
                flex-wrap: wrap;
            }
            
            .temp-input { 
                width: 90px; 
                padding: 12px; 
                border: 2px solid rgba(212, 175, 55, 0.3); 
                border-radius: 12px; 
                text-align: center; 
                font-size: 16px;
                font-weight: 500;
                background: rgba(255, 255, 255, 0.9);
                color: var(--wine-dark);
                transition: all 0.3s ease;
            }
            
            .temp-input:focus {
                outline: none;
                border-color: var(--gold-accent);
                box-shadow: 0 0 0 3px rgba(212, 175, 55, 0.2);
            }
            
            .mode-switch { 
                display: flex; 
                gap: 12px; 
                justify-content: center; 
                margin: 1.5em 0;
                flex-wrap: wrap;
            }
            
            @media (max-width: 768px) {
                .dashboard {
                    margin: 10px;
                    padding: 2em 1.5em;
                }
                
                .cards {
                    grid-template-columns: 1fr;
                }
                
                .temp-control {
                    flex-direction: column;
                    gap: 8px;
                }
                
                .mode-switch {
                    flex-direction: column;
                    align-items: center;
                }
                
                .control-btn {
                    width: 200px;
                }
            }
        </style>
    </head>
    <body>
        <div class='dashboard'>
            <h1>🍷 %DEVICE_NAME% </h1>
            <ul class='info-list'>
                <li><span class='wifi-icon'><svg width='22' height='22' fill='none' stroke='#7b1fa2' stroke-width='2' stroke-linecap='round' stroke-linejoin='round'><path d='M1 10a21 21 0 0 1 22 0'/><path d='M5 14a15 15 0 0 1 14 0'/><path d='M9 18a7 7 0 0 1 6 0'/><circle cx='12' cy='21' r='1'/></svg></span><span class='info-label'>IP Address:</span> <span class='info-value'>%IP%</span></li>
                <li><span class='info-label'>SSID:</span> <span class='info-value'>%SSID%</span></li>
                <li><span class='info-label'>Signal:</span> <span class='badge'>%RSSI% dBm</span></li>
                <li><span class='info-label'>Version:</span> <span class='info-value'>%VERSION%</span></li>
            </ul>
            <div class='cards'>
                %TEMPINFO%
                %TARGETINFO%
                %CONTROLINFO%
            </div>
            <div class='control-section'>
                <h3 style='color: #7b1fa2; margin-bottom: 1em;'>Climate Control</h3>
                <div class='mode-switch'>
                    <button id='auto-btn' class='control-btn %AUTO_CLASS%' onclick='setControlMode("auto")'>
                        Automatic
                    </button>
                    <button id='manual-btn' class='control-btn %MANUAL_CLASS%' onclick='setControlMode("manual")'>
                        Manual
                    </button>
                </div>
                <div class='temp-control'>
                    <label for='target-temp'>Target:</label>
                    <input type='number' id='target-temp' class='temp-input' value='%TARGET_TEMP%' min='%MIN_TEMP%' max='%MAX_TEMP%' step='0.5'>
                    <span>°C</span>
                    <button class='control-btn' onclick='setTargetTemperature()'>Set</button>
                </div>
                <div id='manual-controls' style='%MANUAL_STYLE%'>
                    <button id='relay-btn' class='control-btn %RELAY_CLASS%' onclick='toggleRelay()'>
                        %RELAY_NAME%: %RELAY_STATE%
                    </button>
                </div>
            </div>
        </div>
        <script>
            let controlMode = '%CONTROL_MODE%';
            
            function setControlMode(mode) {
                fetch('/control', {
                    method: 'POST',
                    headers: {'Content-Type': 'application/x-www-form-urlencoded'},
                    body: 'mode=' + mode
                })
                .then(response => response.json())
                .then(data => {
                    if (data.success) {
                        controlMode = data.mode;
                        updateModeButtons(data.mode);
                        console.log('Control mode:', data.mode);
                    }
                })
                .catch(error => console.error('Error:', error));
            }
            
            function setTargetTemperature() {
                const temp = document.getElementById('target-temp').value;
                fetch('/settemp', {
                    method: 'POST',
                    headers: {'Content-Type': 'application/x-www-form-urlencoded'},
                    body: 'temperature=' + temp
                })
                .then(response => response.json())
                .then(data => {
                    if (data.success) {
                        console.log('Target temperature set to:', data.targetTemperature);
                        setTimeout(() => location.reload(), 1000);
                    } else {
                        alert('Error: ' + data.error);
                    }
                })
                .catch(error => console.error('Error:', error));
            }
            
            function toggleRelay() {
                if (controlMode === 'automatic') {
                    alert('Switch to manual mode to control relay directly');
                    return;
                }
                
                const btn = document.getElementById('relay-btn');
                btn.disabled = true;
                const currentState = btn.classList.contains('off') ? false : true;
                const newState = !currentState;
                
                fetch('/relay', {
                    method: 'POST',
                    headers: {'Content-Type': 'application/x-www-form-urlencoded'},
                    body: 'state=' + (newState ? '1' : '0')
                })
                .then(response => response.json())
                .then(data => {
                    if (data.success) {
                        updateRelayButton(data.state);
                    } else {
                        console.error('Relay control failed:', data.error);
                    }
                })
                .catch(error => {
                    console.error('Error:', error);
                })
                .finally(() => {
                    btn.disabled = false;
                });
            }
            
            function updateModeButtons(mode) {
                const autoBtn = document.getElementById('auto-btn');
                const manualBtn = document.getElementById('manual-btn');
                const manualControls = document.getElementById('manual-controls');
                
                if (mode === 'automatic') {
                    autoBtn.classList.remove('secondary');
                    manualBtn.classList.add('secondary');
                    manualControls.style.display = 'none';
                } else {
                    autoBtn.classList.add('secondary');
                    manualBtn.classList.remove('secondary');
                    manualControls.style.display = 'block';
                }
            }
            
            function updateRelayButton(state) {
                const btn = document.getElementById('relay-btn');
                if (state) {
                    btn.classList.remove('off');
                    btn.textContent = '%RELAY_NAME%: ON';
                } else {
                    btn.classList.add('off');
                    btn.textContent = '%RELAY_NAME%: OFF';
                }
            }
            
            // Auto-refresh every 30 seconds
            setInterval(() => {
                fetch('/api/status')
                .then(response => response.json())
                .then(data => {
                    // Update display with fresh data
                    console.log('Status update:', data);
                })
                .catch(error => console.error('Auto-refresh error:', error));
            }, 30000);
        </script>
    </body>
    </html>
    )rawliteral";
      
    String tempInfo;
    String tempStatus = getTemperatureStatus(t);
    
    if (tempStatus == "Error") {
        tempInfo = "<div class='card error'>DS18B20 Sensor: Error reading data</div>";    } else {
        tempInfo = "<div class='card'>"
            "<div class='icon'>🌡️</div>"
            "<div class='label'>Cellar Temperature</div>"
            "<div class='value'>" + String(t, 1) + " °C</div>"
            "<div class='badge'>" + tempStatus + "</div>"
            "</div>";
    }
    
    String targetInfo = "<div class='card'>"
        "<div class='icon'>🎯</div>"
        "<div class='label'>Optimal Temperature</div>"
        "<div class='value'>" + String(targetTemperature, 1) + " °C</div>"
        "<div class='badge'>Target</div>"
        "</div>";
    
    String controlInfo = "<div class='card'>"
        "<div class='icon'>⚙️</div>"
        "<div class='label'>Cooling System</div>"
        "<div class='value'>" + getControlStatus() + "</div>"
        "<div class='badge " + String(controlEnabled ? (coolingActive ? "cooling" : "idle") : "manual") + "'>" + 
        String(controlEnabled ? "Auto" : "Manual") + "</div>"
        "</div>";
    
    html.replace("%DEVICE_NAME%", DEVICE_NAME);
    html.replace("%IP%", WiFi.localIP().toString());
    html.replace("%SSID%", WiFi.SSID());
    html.replace("%RSSI%", String(WiFi.RSSI()));
    html.replace("%VERSION%", DEVICE_VERSION);
    html.replace("%TEMPINFO%", tempInfo);
    html.replace("%TARGETINFO%", targetInfo);
    html.replace("%CONTROLINFO%", controlInfo);
    html.replace("%TARGET_TEMP%", String(targetTemperature, 1));
    html.replace("%MIN_TEMP%", String(MIN_TARGET_TEMPERATURE, 1));
    html.replace("%MAX_TEMP%", String(MAX_TARGET_TEMPERATURE, 1));
    html.replace("%RELAY_NAME%", relay_name);
    html.replace("%RELAY_STATE%", relay_state ? "ON" : "OFF");
    html.replace("%RELAY_CLASS%", relay_state ? "" : "off");
    html.replace("%CONTROL_MODE%", controlEnabled ? "automatic" : "manual");
    html.replace("%AUTO_CLASS%", controlEnabled ? "" : "secondary");
    html.replace("%MANUAL_CLASS%", controlEnabled ? "secondary" : "");
    html.replace("%MANUAL_STYLE%", controlEnabled ? "display: none;" : "display: block;");
    
    server.send(200, "text/html", html);
}

// Temperature Control Logic
void updateTemperatureControl() {
    if (!controlEnabled) return;
    
    unsigned long currentTime = millis();
    if (currentTime - lastControlUpdate < CONTROL_UPDATE_INTERVAL) {
        return; // Not time to update yet
    }
    
    lastControlUpdate = currentTime;
    float currentTemp = readTemperature();
    
    // Skip control if temperature reading is invalid
    if (isnan(currentTemp) || currentTemp == DEVICE_DISCONNECTED_C) {
        if (ENABLE_DEBUG_OUTPUT) {
            Serial.println("⚠️  Temperature control skipped - invalid sensor reading");
        }
        return;
    }
    
    // Hysteresis control logic
    bool shouldCool = false;
    
    if (!coolingActive) {
        // Start cooling if temperature is above target + hysteresis
        if (currentTemp > targetTemperature + TEMPERATURE_HYSTERESIS) {
            shouldCool = true;
            coolingActive = true;
            if (ENABLE_DEBUG_OUTPUT) {
                Serial.printf("❄️  Starting cooling: %.1f°C > %.1f°C (target + hysteresis)\n", 
                             currentTemp, targetTemperature + TEMPERATURE_HYSTERESIS);
            }
        }
    } else {
        // Stop cooling if temperature is below target - hysteresis
        if (currentTemp < targetTemperature - TEMPERATURE_HYSTERESIS) {
            shouldCool = false;
            coolingActive = false;
            if (ENABLE_DEBUG_OUTPUT) {
                Serial.printf("🔥 Stopping cooling: %.1f°C < %.1f°C (target - hysteresis)\n", 
                             currentTemp, targetTemperature - TEMPERATURE_HYSTERESIS);
            }
        } else {
            shouldCool = true; // Continue cooling
        }
    }
    
    // Update relay state if needed
    if (shouldCool != relay_state) {
        setRelay(shouldCool);
        if (ENABLE_DEBUG_OUTPUT) {
            Serial.printf("🌡️  Temperature: %.1f°C | Target: %.1f°C | Cooling: %s\n", 
                         currentTemp, targetTemperature, shouldCool ? "ON" : "OFF");
        }
    }
}

String getControlStatus() {
    if (!controlEnabled) return "Manual";
    if (coolingActive) return "Cooling";
    return "Idle";
}

// Configuration validation
void validateConfiguration() {
    if (ENABLE_DEBUG_OUTPUT) {
        Serial.println("🔍 Validating configuration...");
        
        // Check temperature thresholds
        if (TEMP_COLD_THRESHOLD >= TEMP_WARM_THRESHOLD) {
            Serial.println("⚠️  Warning: TEMP_COLD_THRESHOLD should be less than TEMP_WARM_THRESHOLD");
        }
        
        // Check GPIO pins
        if (ONE_WIRE_BUS == RELAY_PIN) {
            Serial.println("❌ Error: ONE_WIRE_BUS and RELAY_PIN cannot use the same GPIO");
        }
        
        // Check intervals
        if (SENSOR_READ_INTERVAL < 1000) {
            Serial.println("⚠️  Warning: SENSOR_READ_INTERVAL < 1000ms may cause instability");
        }
        
        Serial.println("✅ Configuration validation complete");
    }
}

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);
    
    if (ENABLE_DEBUG_OUTPUT) {
        Serial.println();
        Serial.println("========================================");
        Serial.printf("🍷 %s v%s\n", DEVICE_NAME, DEVICE_VERSION);
        Serial.println("🔧 ESP8266 Wine Fridge Controller");
        Serial.println("========================================");
        Serial.printf("🌡️  Temperature sensor: GPIO%d\n", ONE_WIRE_BUS);
        Serial.printf("⚡ Relay control: GPIO%d\n", RELAY_PIN);
        Serial.printf("🔄 Read interval: %dms\n", SENSOR_READ_INTERVAL);        Serial.println("========================================");
    }
    
    // Validate configuration
    validateConfiguration();
    
    WiFi.mode(WIFI_STA); // Station mode
    WiFiManager wm;
    // Uncomment the next line to reset saved credentials
    // wm.resetSettings();
    
    // Configure AP settings from config
    wm.setConfigPortalTimeout(CONFIG_PORTAL_TIMEOUT / 1000); // Convert ms to seconds
      bool res = wm.autoConnect(AP_SSID, AP_PASSWORD);
    if (!res) {
        if (ENABLE_DEBUG_OUTPUT) {
            Serial.println("❌ Failed to connect. Restarting...");
        }
        delay(3000);
        ESP.restart();
    } else {
        if (ENABLE_DEBUG_OUTPUT) {
            Serial.println("✅ WiFi Connected!");
            Serial.print("📍 Local IP: ");
            Serial.println(WiFi.localIP());
            Serial.printf("📡 SSID: %s\n", WiFi.SSID().c_str());
            Serial.printf("📊 Signal: %d dBm\n", WiFi.RSSI());
        }
    }
      // Initialize GPIO pins
    initializeGPIO();
    
    sensors.begin();
    printSensorDebug();
    
    // Initialize mDNS service for Home Assistant discovery
    if (MDNS.begin("winekeeper")) {
        if (ENABLE_DEBUG_OUTPUT) {
            Serial.println("✅ mDNS responder started");
            Serial.println("🔍 Device discoverable as 'winekeeper.local'");
        }
        
        // Add HTTP service for discovery
        MDNS.addService("http", "tcp", WEB_SERVER_PORT);
        MDNS.addServiceTxt("http", "tcp", "device_type", "wine_controller");
        MDNS.addServiceTxt("http", "tcp", "manufacturer", "custom");
        MDNS.addServiceTxt("http", "tcp", "model", "ESP8266_Wine_Keeper");
        MDNS.addServiceTxt("http", "tcp", "version", DEVICE_VERSION);
        MDNS.addServiceTxt("http", "tcp", "api_endpoints", "/api/status,/api/relay");
        
        if (ENABLE_DEBUG_OUTPUT) {
            Serial.println("📡 mDNS service registered with metadata");
        }
    } else {
        if (ENABLE_DEBUG_OUTPUT) {
            Serial.println("❌ Error setting up mDNS responder");
        }
    }
      // Setup web server routes
    server.on("/", handleRoot);
    server.on("/relay", HTTP_POST, handleRelayControl);
    server.on("/settemp", HTTP_POST, handleSetTemperature);
    server.on("/control", HTTP_POST, handleControlMode);
    server.on("/api/relay", HTTP_GET, handleApiRelay);
    server.on("/api/status", HTTP_GET, handleApiStatus);
    server.on("/api/temperature/set", HTTP_POST, handleSetTemperature);
    server.on("/api/control/mode", HTTP_POST, handleControlMode);
    server.on("/api/status", HTTP_GET, handleApiStatus);
      server.begin();
    if (ENABLE_DEBUG_OUTPUT) {
        Serial.printf("🌐 Web server started on port %d\n", WEB_SERVER_PORT);
        Serial.printf("🔗 Open http://%s\n", WiFi.localIP().toString().c_str());
        Serial.printf("🍷 %s v%s ready!\n", DEVICE_NAME, DEVICE_VERSION);
    }
    
    // Validate configuration
    validateConfiguration();
}

void loop() {
    server.handleClient();
    MDNS.update(); // Keep mDNS service alive
    
    // Update automatic temperature control
    updateTemperatureControl();
}
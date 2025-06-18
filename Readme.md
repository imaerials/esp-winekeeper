# ESP Wine Cooler 🍷

A professional smart wine cooler system featuring automatic temperature control, precision cooling, and comprehensive monitoring based on ESP8266 with DS18B20 temperature sensing and peltier cooling control.

## 🚀 Quick Start

1. **Flash firmware** to ESP8266 NodeMCU v2
2. **Connect hardware**: DS18B20 to GPIO4, relay to GPIO13  
3. **Setup WiFi**: Connect to "WineFridge-AP" and configure network
4. **Set temperature**: Access web interface, set target temperature
5. **Enable auto mode**: Activate automatic temperature control

## ✨ Key Features

- **🌡️ Precision Control**: ±0.5°C temperature accuracy with hysteresis
- **🍷 Wine-Optimized**: 5°C-20°C range covers all wine types
- **🤖 Intelligent Automation**: Set-and-forget automatic cooling control
- **📱 Modern Web Dashboard**: Real-time monitoring and control
- **⚡ Energy Efficient**: Smart peltier control minimizes power usage
- **🔌 Professional API**: Complete REST API for automation
- **🛡️ Safety Features**: Sensor validation and error recovery

## 🍷 Wine Storage Guide

| Wine Type | Temperature | Example Wines |
|-----------|-------------|---------------|
| **Sparkling** | 6-8°C | Champagne, Prosecco |
| **White** | 7-10°C | Chardonnay, Sauvignon Blanc |
| **General Storage** | 12°C | Long-term wine preservation |
| **Red** | 14-18°C | Bordeaux, Cabernet, Merlot |

## 🔧 Hardware Requirements

- **ESP8266 NodeMCU v2** - Main controller
- **DS18B20 Temperature Sensor** - High precision (±0.5°C)
- **4.7kΩ Pull-up Resistor** - For DS18B20 signal stability
- **Relay Module** - Active-low compatible for peltier control
- **Peltier Cooler (TEC)** - Thermoelectric cooling element
- **Power Supply** - For peltier operation
- **Insulated Container** - Wine storage housing

### Pin Configuration
- **GPIO4**: DS18B20 temperature sensor (ONE_WIRE_BUS)
- **GPIO13**: Relay module control (RELAY_PIN, active-low)

## 🌐 Web Interface

Access the responsive dashboard at the device's IP address:

### Dashboard Features
- **Real-time Temperature Display** with visual status indicators
- **Target Temperature Control** (5°C - 20°C range with validation)
- **Automatic/Manual Mode Switching** for flexible operation
- **Cooling Status Indicator** showing peltier cooler state
- **Network Information** displaying connectivity details
- **Mobile-Responsive Design** for any device

### Control Modes
- **Automatic Mode**: Maintains target temperature with hysteresis control
- **Manual Mode**: Direct relay control for testing or override

## 🔌 API Reference

### Core Endpoints

#### Get System Status
```bash
GET /api/status
```
Returns complete system information including temperature, control status, and relay state.

#### Set Target Temperature  
```bash
POST /settemp
Content-Type: application/x-www-form-urlencoded
Body: temperature=12.0
```

#### Control Mode
```bash
POST /control  
Body: mode=auto    # or mode=manual
```

#### Manual Relay Control
```bash
POST /relay
Body: state=1      # 1=ON, 0=OFF (manual mode only)
```

### API Response Examples

**Status Response:**
```json
{
  "temperature": {
    "current": 13.8,
    "target": 12.0,
    "status": "Warm"
  },
  "control": {
    "enabled": true,
    "status": "Cooling",
    "hysteresis": 0.5
  },
  "relay": {
    "state": true,
    "name": "Peltier Cooler"
  }
}
```

## 🧠 Intelligent Control Algorithm

### Hysteresis Logic (Example: 12°C Target)
1. **Cooling Starts**: Temperature rises above 12.5°C (target + 0.5°C)
2. **Cooling Continues**: While temperature remains above 11.5°C (target - 0.5°C)  
3. **Cooling Stops**: Temperature drops below 11.5°C
4. **Idle State**: Until temperature rises above 12.5°C again

### Benefits
- ✅ **Prevents Oscillation**: Avoids frequent on/off cycling
- ✅ **Energy Efficient**: Minimizes power consumption
- ✅ **Wine Protection**: Stable temperature prevents degradation
- ✅ **Hardware Longevity**: Reduces relay wear

## 📋 Setup Instructions

### 1. Hardware Assembly
```
DS18B20 Wiring:
- VCC → 3.3V
- GND → GND  
- Data → GPIO4 (with 4.7kΩ pull-up to 3.3V)

Relay Module:
- VCC → 5V or 3.3V
- GND → GND
- IN → GPIO13

Peltier Connection:
- Connect peltier cooler to relay output
- Ensure adequate power supply for peltier
```

### 2. Software Setup
```bash
# Using PlatformIO
pio run                    # Build project
pio run --target upload    # Flash to device
pio device monitor         # Monitor serial output
```

### 3. WiFi Configuration
- Device creates "WineFridge-AP" on first boot
- Password: "winekeeper123"
- Connect and configure your WiFi credentials
- Device remembers settings for automatic reconnection

### 4. Initial Operation
- Access web interface via device IP
- Set target temperature for your wine type
- Enable automatic mode
- Monitor real-time cooling status

## ⚙️ Configuration

Key settings in `include/config.h`:

### Temperature Control
```cpp
#define DEFAULT_TARGET_TEMPERATURE 12.0    // Optimal wine storage
#define MIN_TARGET_TEMPERATURE 5.0         // Sparkling wines
#define MAX_TARGET_TEMPERATURE 20.0        // Red wine serving
#define TEMPERATURE_HYSTERESIS 0.5         // ±0.5°C deadband
```

### Hardware Settings
```cpp
#define ONE_WIRE_BUS 4                      // DS18B20 pin
#define RELAY_PIN 13                        // Relay control pin
#define RELAY_ACTIVE_LOW true               // Active-low relay logic
```

### Network Configuration
```cpp
#define AP_SSID "WineFridge-AP"            // Setup access point
#define AP_PASSWORD "winekeeper123"         // AP password
```

## 📊 Performance Metrics

- **Memory Usage**: 52.3% RAM (42,804 / 81,920 bytes)
- **Flash Usage**: 36.5% (381,399 / 1,044,464 bytes)
- **Temperature Accuracy**: ±0.5°C precision
- **Response Time**: 5-second control updates
- **Sensor Reading**: 2-second intervals

## 🛡️ Safety & Reliability Features

- **Temperature Validation**: Sensor error detection and recovery
- **Range Protection**: Prevents harmful temperature settings
- **Graceful WiFi Reconnection**: Automatic network recovery
- **Relay State Persistence**: Maintains state during operations
- **Visual Feedback**: Clear status indication for all operations
- **Error Recovery**: Automatic system recovery from faults

## 🔍 Troubleshooting

| Issue | Solution |
|-------|----------|
| **No WiFi Connection** | Connect to "WineFridge-AP" for configuration |
| **Temperature Errors** | Check DS18B20 wiring and 4.7kΩ pull-up resistor |
| **Relay Not Working** | Verify GPIO13 connections and relay compatibility |
| **Web Interface Issues** | Check device IP in serial monitor |
| **Inaccurate Readings** | Ensure proper sensor mounting and insulation |

## 🔮 Future Enhancements

### Planned Features
- **Multiple Temperature Zones**: Independent control for different wine types
- **Humidity Control**: Optimal wine storage environment
- **Data Logging**: Historical temperature tracking
- **Smart Scheduling**: Different temperatures for storage vs serving
- **Mobile App**: Dedicated smartphone application
- **Voice Control**: Alexa/Google Assistant integration

## 📁 Project Structure

```
esp-winekeeper/
├── src/main.cpp              # Wine cooler controller (715+ lines)
├── include/config.h          # Configuration settings
├── platformio.ini            # Build configuration  
├── README.md                 # This comprehensive guide
└── lib/                      # Dependencies (ArduinoJson, WiFiManager)
```



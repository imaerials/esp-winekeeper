# ESP Wine Cooler

A smart wine cooler monitoring and automatic temperature control system based on ESP8266 with DS18B20 temperature sensing and peltier cooling control.

## Features

- **🌡️ Temperature Monitoring**: Precise DS18B20 sensor for accurate readings
- **❄️ Automatic Temperature Control**: Set target temperature with hysteresis control  
- **⚡ Peltier Cooling Control**: Relay-controlled peltier cell for efficient cooling
- **📱 Modern Web Interface**: Responsive dashboard for monitoring and control
- **🔧 Manual Override**: Switch between automatic and manual control modes
- **📡 WiFi Configuration**: Easy setup with WiFiManager captive portal
- **🔌 RESTful API**: Complete API for automation and integration

## Temperature Control

### Automatic Mode
- **Target Range**: 5°C to 20°C (ideal for wine storage)
- **Hysteresis Control**: ±0.5°C deadband prevents frequent cycling
- **Smart Logic**: Cooling starts when temp exceeds target + 0.5°C
- **Energy Efficient**: Cooling stops when temp drops below target - 0.5°C

### Wine Storage Temperatures
- **Red Wines**: 14-18°C (Bordeaux, Cabernet, Merlot)
- **White Wines**: 7-10°C (Chardonnay, Sauvignon Blanc)  
- **Sparkling Wines**: 6-8°C (Champagne, Prosecco)
- **General Storage**: 12°C (optimal for most wines)

## Hardware Requirements

- **ESP8266 board** (NodeMCU v2 recommended)
- **DS18B20 temperature sensor** with 4.7kΩ pull-up resistor
- **Relay module** (active-low compatible)
- **Peltier cooler** (TEC) with power supply
- **Wine storage container** or cooler housing

## Pin Configuration

- **GPIO4**: DS18B20 temperature sensor (ONE_WIRE_BUS)
- **GPIO13**: Relay module control (RELAY_PIN)

## Setup Instructions

1. **Hardware Assembly**:
   - Connect DS18B20 to GPIO4 with appropriate pull-up resistor
   - Connect relay module to GPIO13
   - Connect relay to wine fridge power control

2. **WiFi Configuration**:
   - On first boot, the device creates an access point "WineFridge-AP"
   - Connect to this network and configure your WiFi credentials
   - The device will remember settings for future connections

3. **Web Interface**:
   - After WiFi connection, access the dashboard via the device's IP address
   - Monitor temperature in real-time
   - Control relay (wine fridge) with a single click

## Web Interface Features

- **🌡️ Temperature Display**: Current temperature with visual status indicators  
- **🎯 Target Setting**: Adjustable setpoint with range validation (5-20°C)
- **⚙️ Control Mode**: Switch between automatic and manual operation
- **❄️ Cooling Status**: Real-time indication of peltier cooler state
- **📡 Network Information**: IP address, SSID, and signal strength
- **📱 Responsive Design**: Works seamlessly on desktop and mobile devices

## API Endpoints

### Temperature Control
- `POST /settemp` - Set target temperature (5°C - 20°C)
- `POST /control` - Switch between automatic/manual modes
- `GET /api/status` - Get complete system status (temperature, control, relay)

### Legacy/Manual Control  
- `POST /relay` - Manual relay control (manual mode only)
- `GET /api/relay` - Get relay status

### Examples
```bash
# Set wine storage temperature to 12°C
curl -X POST http://192.168.1.100/settemp -d "temperature=12.0"

# Enable automatic temperature control
curl -X POST http://192.168.1.100/control -d "mode=auto"

# Get complete status
curl http://192.168.1.100/api/status
```

- `GET /`: Main dashboard
- `POST /relay`: Control relay state (parameter: `state=1` or `state=0`)
- `GET /api/relay`: Get current relay status (JSON)

## Temperature Thresholds

- **Cold**: < 10°C
- **OK**: 10°C - 20°C
- **Warm**: > 20°C

## Build and Upload

Using PlatformIO:

```bash
# Build the project
pio run

# Upload to device
pio run --target upload

# Monitor serial output
pio device monitor
```

## Relay Logic

The relay uses **active-low logic** (common for relay modules):
- GPIO13 = LOW → Relay ON (wine fridge powered)
- GPIO13 = HIGH → Relay OFF (wine fridge off)

## Safety Features

- Temperature sensor error detection
- Graceful WiFi reconnection
- Relay state persistence during web operations
- Visual feedback for all operations

## Configuration Management

The project uses a centralized configuration system in `include/config.h` for easy customization:

### Device Settings
- **DEVICE_NAME**: "WineFridge" - Displayed in web interface
- **DEVICE_VERSION**: "1.0.0" - Version shown in dashboard
- **WEB_SERVER_PORT**: 80 - HTTP server port

### Hardware Configuration
- **ONE_WIRE_BUS**: GPIO4 - DS18B20 temperature sensor pin
- **RELAY_PIN**: GPIO13 - Relay control pin
- **RELAY_ACTIVE_LOW**: true - Most relay modules use active-low logic

### Temperature Settings
- **TEMP_COLD_THRESHOLD**: 10.0°C - Below this is "Cold"
- **TEMP_WARM_THRESHOLD**: 20.0°C - Above this is "Warm"
- **SENSOR_READ_INTERVAL**: 2000ms - Temperature reading frequency

### WiFi Configuration
- **AP_SSID**: "WineFridge-AP" - Access point name for setup
- **AP_PASSWORD**: "winekeeper123" - Access point password
- **CONFIG_PORTAL_TIMEOUT**: 300000ms - 5 minutes setup timeout

### Debug Settings
- **SERIAL_BAUD_RATE**: 115200 - Serial communication speed
- **ENABLE_DEBUG_OUTPUT**: true - Enable detailed logging

### Safety Features
- **ENABLE_TEMPERATURE_VALIDATION**: true - Validate sensor readings
- **MIN_VALID_TEMPERATURE**: -40.0°C - Minimum acceptable temperature
- **MAX_VALID_TEMPERATURE**: 80.0°C - Maximum acceptable temperature

## Customization

To customize the wine fridge controller, edit the values in `include/config.h`:
- Change temperature thresholds for different wine types
- Modify device name and branding
- Adjust sensor reading intervals
- Configure different GPIO pins
- Enable/disable debug output

## Troubleshooting

1. **No WiFi Connection**: Device will create "WineFridge-AP" access point for configuration
2. **Temperature Errors**: Check DS18B20 wiring and connections
3. **Relay Not Working**: Verify GPIO13 connections and relay module compatibility
4. **Web Interface Issues**: Check device IP address in serial monitor

## License

This project is open source and available under the MIT License.


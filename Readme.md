# ESP Wine Keeper

A wine fridge monitoring and control system based on ESP8266 with temperature sensing and relay control capabilities.

## Features

- **Temperature Monitoring**: DS18B20 sensor for accurate temperature readings
- **Relay Control**: GPIO13 relay control for wine fridge management
- **WiFi Configuration**: WiFiManager for easy network setup
- **Web Interface**: Modern responsive dashboard for monitoring and control
- **Real-time Control**: Toggle relay through web interface

## Hardware Requirements

- ESP8266 board (NodeMCU v2 recommended)
- DS18B20 temperature sensor
- Relay module (connected to GPIO13)
- Wine fridge or cooling system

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

- **Temperature Display**: Current temperature with visual indicators (Cold/OK/Warm)
- **Network Information**: IP address, SSID, and signal strength
- **Relay Control**: Toggle wine fridge on/off with immediate feedback
- **Responsive Design**: Works on desktop and mobile devices

## API Endpoints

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


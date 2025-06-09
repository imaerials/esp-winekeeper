#ifndef CONFIG_H
#define CONFIG_H

// Device Information
#define DEVICE_NAME "WineFridge"
#define DEVICE_VERSION "1.0.0"
#define WEB_SERVER_PORT 80

// WiFi Configuration
#define AP_SSID "WineFridge-AP"
#define AP_PASSWORD "winekeeper123"
#define CONFIG_PORTAL_TIMEOUT 300000  // 5 minutes in milliseconds

// GPIO Pin Definitions
#define ONE_WIRE_BUS 4      // GPIO pin connected to the DS18B20 sensor
#define RELAY_PIN 13        // GPIO pin connected to the relay module

// Temperature Sensor Configuration
#define TEMPERATURE_PRECISION 9
#define SENSOR_READ_INTERVAL 2000   // Read sensor every 2 seconds

// Temperature Thresholds (in Celsius)
#define TEMP_COLD_THRESHOLD 10.0    // Below this is considered cold
#define TEMP_WARM_THRESHOLD 20.0    // Above this is considered warm

// Relay Configuration
#define RELAY_ACTIVE_LOW true       // Most relay modules are active-low
#define RELAY_DEFAULT_STATE false   // Default relay state (OFF)

// Web Interface Configuration
#define RELAY_CONTROL_NAME "Wine Fridge Control"
#define ENABLE_API_ENDPOINTS true
#define ENABLE_CORS_HEADERS true

// Serial Configuration
#define SERIAL_BAUD_RATE 115200
#define ENABLE_DEBUG_OUTPUT true

// Network Configuration
#define WIFI_CONNECTION_TIMEOUT 10000   // 10 seconds
#define WIFI_RECONNECT_INTERVAL 30000   // 30 seconds

// Memory Configuration
#define JSON_BUFFER_SIZE 256

// Safety Features
#define WATCHDOG_TIMEOUT 60000      // 60 seconds
#define ENABLE_TEMPERATURE_VALIDATION true
#define MIN_VALID_TEMPERATURE -40.0
#define MAX_VALID_TEMPERATURE 80.0

#endif // CONFIG_H

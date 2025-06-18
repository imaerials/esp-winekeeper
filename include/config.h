#ifndef CONFIG_H
#define CONFIG_H

// Device Information
#define DEVICE_NAME "WineGuardian"
#define DEVICE_VERSION "1.0.0"
#define WEB_SERVER_PORT 80

// WiFi Configuration
#define AP_SSID "WineGuardian-AP"
#define AP_PASSWORD "wineguardian123"
#define CONFIG_PORTAL_TIMEOUT 300000  // 5 minutes in milliseconds

// GPIO Pin Definitions
#define ONE_WIRE_BUS 4      // GPIO pin connected to the DS18B20 sensor
#define RELAY_PIN 13        // GPIO pin connected to the relay module

// Temperature Sensor Configuration
#define TEMPERATURE_PRECISION 9
#define SENSOR_READ_INTERVAL 2000   // Read sensor every 2 seconds

// Temperature Control Configuration
#define DEFAULT_TARGET_TEMPERATURE 14.0  // Default wine storage temperature (°C)
#define MIN_TARGET_TEMPERATURE 5.0       // Minimum settable temperature
#define MAX_TARGET_TEMPERATURE 22.0      // Maximum settable temperature
#define TEMPERATURE_HYSTERESIS 0.5       // Temperature deadband (±0.5°C)
#define CONTROL_UPDATE_INTERVAL 5000     // Update control every 5 seconds

// Temperature Thresholds (for display status)
#define TEMP_COLD_THRESHOLD 10.0    // Below this is considered cold
#define TEMP_WARM_THRESHOLD 16.0    // Above this is considered warm

// Peltier/Relay Configuration
#define RELAY_ACTIVE_LOW false      // Relay module is active-high (fixed: was inverted)
#define RELAY_DEFAULT_STATE false   // Default relay state (OFF)
#define PELTIER_CONTROL_NAME "Cooling Device"

// Web Interface Configuration
#define ENABLE_API_ENDPOINTS true
#define ENABLE_CORS_HEADERS true
#define ENABLE_TEMPERATURE_CONTROL true  // Enable automatic temperature control

// Serial Configuration
#define SERIAL_BAUD_RATE 115200
#define ENABLE_DEBUG_OUTPUT true

// Network Configuration
#define WIFI_CONNECTION_TIMEOUT 10000   // 10 seconds
#define WIFI_RECONNECT_INTERVAL 30000   // 30 seconds

// Memory Configuration
#define JSON_BUFFER_SIZE 256
#define HTML_BUFFER_RESERVE 8192
#define RESPONSE_BUFFER_RESERVE 256

// Performance Configuration
#define TEMPERATURE_CACHE_INTERVAL 2000  // Cache temperature for 2 seconds
#define ENABLE_PROGMEM_HTML true         // Store HTML in program memory
#define LOOP_DELAY_MS 10                 // Small delay in main loop
#define REMOVE_VISUAL_EFFECTS true       // Remove CSS animations/transitions for performance

// Safety Features
#define WATCHDOG_TIMEOUT 60000      // 60 seconds
#define ENABLE_TEMPERATURE_VALIDATION true
#define MIN_VALID_TEMPERATURE -40.0
#define MAX_VALID_TEMPERATURE 80.0

#endif // CONFIG_H

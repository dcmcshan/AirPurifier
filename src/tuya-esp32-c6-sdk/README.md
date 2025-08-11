# Tuya ESP32-C6 SDK

A port of the Tuya MCU communication protocol for ESP32-C6 microcontrollers, based on community implementations and reverse-engineered protocols.

## Overview

This SDK provides a complete implementation of the Tuya MCU communication protocol for ESP32-C6 devices. It enables ESP32-C6 microcontrollers to communicate with Tuya WiFi modules and integrate with the Tuya IoT ecosystem.

## Features

- **Full Tuya MCU Protocol Support**: Implements the complete Tuya MCU communication protocol
- **ESP32-C6 Optimized**: Specifically designed for ESP32-C6 hardware and ESP-IDF v5.3.3
- **WiFi 6 Support**: Leverages ESP32-C6's WiFi 6 capabilities for enhanced performance
- **Multiple Data Point Types**: Supports all Tuya data point types (Boolean, Value, String, Enum, Raw)
- **State Machine**: Robust state machine implementation for reliable communication
- **Callback System**: Flexible callback system for handling data points and state changes
- **Error Handling**: Comprehensive error handling and recovery mechanisms
- **Power Management**: Enhanced power management features for ESP32-C6

## Hardware Requirements

- ESP32-C6 development board
- Tuya WiFi module (compatible with Tuya MCU protocol)
- UART connection between ESP32-C6 and Tuya module

## Software Requirements

- ESP-IDF v5.3.3 or later
- GCC 12.2.0 or later
- CMake 3.16 or later

## Installation

1. **Clone the repository**:
   ```bash
   git clone <repository-url>
   cd tuya-esp32-c6-sdk
   ```

2. **Set up ESP-IDF environment**:
   ```bash
   source ~/setup-tuya-esp32c6-env.sh
   # or manually source ESP-IDF
   source $IDF_PATH/export.sh
   ```

3. **Build the example**:
   ```bash
   cd examples/tuya_example
   idf.py build
   ```

4. **Flash to your ESP32-C6**:
   ```bash
   idf.py -p /dev/cu.usbmodem2101 flash monitor
   ```

## Usage

### Basic Initialization

```c
#include "tuya_mcu_driver.h"

// Configure Tuya MCU driver
tuya_config_t config = {
    .uart_num = UART_NUM_0,
    .uart_tx_pin = GPIO_NUM_21,
    .uart_rx_pin = GPIO_NUM_20,
    .uart_baud_rate = 9600,
    .led_pin = GPIO_NUM_8,
    .button_pin = GPIO_NUM_9,
    .low_power_mode = false,
    .heartbeat_interval = 10000,
    .timeout_ms = 1000
};

// Initialize driver
esp_err_t ret = tuya_mcu_init(&config);
if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to initialize Tuya MCU driver");
    return;
}

// Start communication
ret = tuya_mcu_start();
if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to start Tuya MCU communication");
    return;
}
```

### Setting Up Callbacks

```c
// Data point callback
void tuya_dp_callback(uint8_t dp_id, uint8_t dp_type, const uint8_t *value, size_t len)
{
    ESP_LOGI(TAG, "DP %d received: type=%d, len=%d", dp_id, dp_type, len);
    // Handle data point
}

// State change callback
void tuya_state_callback(tuya_state_t state)
{
    ESP_LOGI(TAG, "Tuya state changed to: %d", state);
}

// WiFi state callback
void tuya_wifi_callback(bool connected)
{
    ESP_LOGI(TAG, "WiFi %s", connected ? "connected" : "disconnected");
}

// Set callbacks
tuya_mcu_set_dp_callback(tuya_dp_callback);
tuya_mcu_set_state_callback(tuya_state_callback);
tuya_mcu_set_wifi_callback(tuya_wifi_callback);
```

### Sending Data Points

```c
// Send boolean data point
tuya_mcu_send_bool(1, true);  // Power on

// Send numeric value
tuya_mcu_send_value(3, 75);   // Brightness 75%

// Send string
tuya_mcu_send_string(4, "FF0000");  // Red color

// Send enum
tuya_mcu_send_enum(2, 1);     // Mode 1

// Send raw data
uint8_t raw_data[] = {0x01, 0x02, 0x03};
tuya_mcu_send_raw(10, raw_data, 3);
```

### Getting Data Points

```c
uint8_t value[64];
size_t len;

esp_err_t ret = tuya_mcu_get_dp(1, value, &len);
if (ret == ESP_OK) {
    ESP_LOGI(TAG, "DP 1 value received, length: %d", len);
}
```

## Protocol Details

### Message Format

Tuya MCU protocol messages follow this format:

```
[Header][Length][Command][Data][CRC]
```

- **Header**: 0x55AA (2 bytes)
- **Length**: Data length (2 bytes, little-endian)
- **Command**: Command type (1 byte)
- **Data**: Variable length data
- **CRC**: Checksum (1 byte)

### Command Types

| Command | Value | Description |
|---------|-------|-------------|
| HEARTBEAT | 0x00 | Heartbeat message |
| QUERY_PRODUCT | 0x01 | Product information |
| MCU_CONF | 0x02 | MCU configuration |
| WIFI_STATE | 0x03 | WiFi connection state |
| WIFI_RESET | 0x04 | WiFi reset |
| WIFI_SELECT | 0x05 | WiFi mode selection |
| SET_DP | 0x06 | Set data point |
| STATE | 0x07 | State information |
| QUERY_STATE | 0x08 | Query state |
| SET_TIME | 0x1C | Set time |
| WEATHER_DATA | 0x21 | Weather data |
| SET_RSSI | 0x24 | Set signal strength |

### Data Point Types

| Type | Value | Description |
|------|-------|-------------|
| RAW | 0x00 | Raw data type |
| BOOL | 0x01 | Boolean type |
| VALUE | 0x02 | Numeric value type |
| STRING | 0x03 | String type |
| ENUM | 0x04 | Enumeration type |
| BITMAP | 0x05 | Bitmap/fault type |

## ESP32-C6 Specific Features

### WiFi 6 Capabilities

The ESP32-C6 supports WiFi 6 (802.11ax) which provides:
- Higher throughput
- Better power efficiency
- Improved range
- Enhanced security

### Enhanced GPIO

ESP32-C6 provides 30 programmable GPIO pins compared to 22 on ESP32-C3:
- More available pins for general use
- Enhanced GPIO capabilities
- Better peripheral support

### Power Management

ESP32-C6 features improved power management:
- Lower deep sleep current (~3 μA vs ~5 μA)
- Faster wake-up times
- Better active mode efficiency

## Configuration

### UART Configuration

The SDK uses UART for communication with Tuya modules:

```c
tuya_config_t config = {
    .uart_num = UART_NUM_0,        // UART port
    .uart_tx_pin = GPIO_NUM_21,    // TX pin
    .uart_rx_pin = GPIO_NUM_20,    // RX pin
    .uart_baud_rate = 9600,        // Baud rate
    // ... other settings
};
```

### GPIO Pin Mapping

Recommended GPIO assignments for ESP32-C6:

- **UART0 TX**: GPIO21
- **UART0 RX**: GPIO20
- **LED**: GPIO8 (onboard LED)
- **Button**: GPIO9 (boot button)

### Power Management

```c
tuya_config_t config = {
    // ... other settings
    .low_power_mode = false,       // Enable low power mode
    .heartbeat_interval = 10000,   // Heartbeat interval (ms)
    .timeout_ms = 1000,           // Packet timeout (ms)
};
```

## Examples

### Basic Example

The `examples/tuya_example` directory contains a complete example application that demonstrates:

- Driver initialization and configuration
- Callback setup and handling
- Data point sending and receiving
- WiFi integration
- Button and LED control
- Periodic sensor data transmission

### Building and Running

```bash
cd examples/tuya_example
idf.py build
idf.py -p /dev/cu.usbmodem2101 flash monitor
```

## Troubleshooting

### Common Issues

1. **UART Communication Problems**:
   - Check baud rate settings
   - Verify TX/RX pin connections
   - Ensure proper voltage levels

2. **WiFi Connection Issues**:
   - Verify WiFi credentials
   - Check signal strength
   - Ensure proper network configuration

3. **Data Point Issues**:
   - Verify data point IDs match Tuya device
   - Check data type compatibility
   - Ensure proper data format

### Debug Output

Enable debug logging by setting log level:

```c
esp_log_level_set("TUYA_MCU", ESP_LOG_DEBUG);
```

### Error Codes

Common error codes and their meanings:

- `ESP_ERR_INVALID_ARG`: Invalid parameter
- `ESP_ERR_INVALID_STATE`: Invalid state
- `ESP_ERR_NO_MEM`: Out of memory
- `ESP_ERR_INVALID_CRC`: CRC check failed
- `ESP_ERR_INVALID_SIZE`: Invalid packet size

## API Reference

### Core Functions

- `tuya_mcu_init()`: Initialize driver
- `tuya_mcu_deinit()`: Deinitialize driver
- `tuya_mcu_start()`: Start communication
- `tuya_mcu_stop()`: Stop communication

### Data Point Functions

- `tuya_mcu_send_bool()`: Send boolean data point
- `tuya_mcu_send_value()`: Send numeric data point
- `tuya_mcu_send_string()`: Send string data point
- `tuya_mcu_send_enum()`: Send enum data point
- `tuya_mcu_send_raw()`: Send raw data point
- `tuya_mcu_get_dp()`: Get data point value

### Status Functions

- `tuya_mcu_get_state()`: Get current state
- `tuya_mcu_get_error_count()`: Get error count
- `tuya_mcu_get_packet_count()`: Get packet count
- `tuya_mcu_is_wifi_connected()`: Check WiFi connection
- `tuya_mcu_is_cloud_connected()`: Check cloud connection

### Callback Functions

- `tuya_mcu_set_dp_callback()`: Set data point callback
- `tuya_mcu_set_state_callback()`: Set state change callback
- `tuya_mcu_set_wifi_callback()`: Set WiFi state callback

## Contributing

Contributions are welcome! Please feel free to submit pull requests or open issues for bugs and feature requests.

## License

This project is based on community implementations and is provided as-is for educational and development purposes.

## Acknowledgments

- Tasmota project for Tuya MCU protocol implementation
- OpenBeken project for additional protocol details
- ESP-IDF team for the excellent development framework
- Tuya community for protocol documentation and examples

## Support

For support and questions:
- Check the examples directory
- Review the API documentation
- Open an issue on the project repository
- Consult ESP-IDF documentation for ESP32-C6 specific questions


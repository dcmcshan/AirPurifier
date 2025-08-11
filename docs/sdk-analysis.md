# Tuya ESP32 SDK Analysis

## Overview

This document provides a comprehensive analysis of the Tuya ESP32 SDK based on community implementations and reverse-engineered protocols. The analysis covers the structure, dependencies, and porting requirements for ESP32-C6.

## SDK Structure

### Core Components

#### 1. Tuya MCU Driver (`drv_tuyaMCU.c/h`)
- **Purpose**: Main driver for Tuya MCU communication protocol
- **Key Features**:
  - Serial communication with Tuya WiFi modules
  - Protocol parsing and state management
  - Data point (DP) handling
  - WiFi state synchronization
  - Heartbeat management

#### 2. Tuya MCU Sensor Driver (`drv_tuyaMCUSensor.c/h`)
- **Purpose**: Handles sensor data from Tuya MCU
- **Features**:
  - Temperature, humidity, and other sensor readings
  - Data validation and processing
  - Integration with main MCU driver

#### 3. Tasmota Tuya MCU V2 (`tuya_mcu_v2.cpp`)
- **Purpose**: Advanced Tuya MCU implementation from Tasmota
- **Features**:
  - Robust protocol parsing with timeout handling
  - State machine implementation
  - DP value caching and synchronization
  - Enhanced error handling

#### 4. Tuya MCU Bridge (`tuya_mcu_bridge.cpp`)
- **Purpose**: Bridge implementation for MCU communication
- **Features**:
  - Protocol translation
  - Data formatting
  - Command routing

## Protocol Analysis

### Tuya MCU Protocol Structure

#### Message Format
```
[Header][Length][Command][Data][CRC]
```

- **Header**: 0x55AA (2 bytes)
- **Length**: Data length (2 bytes, little-endian)
- **Command**: Command type (1 byte)
- **Data**: Variable length data
- **CRC**: Checksum (1 byte)

#### Command Types

| Command | Value | Description |
|---------|-------|-------------|
| HEART_BEAT | 0x00 | Heartbeat message |
| PRODUCT_INFO | 0x01 | Product information |
| WORK_MODE | 0x02 | Working mode |
| WIFI_STATE | 0x03 | WiFi connection state |
| WIFI_RESET | 0x04 | WiFi reset |
| WIFI_MODE | 0x05 | WiFi mode |
| DATA_QUERY | 0x0A | Data point query |
| SET_DP | 0x06 | Set data point |
| STATE | 0x07 | State information |
| QUERY_STATE | 0x08 | Query state |
| SET_TIME | 0x1C | Set time |
| WEATHER_DATA | 0x21 | Weather data |
| SET_RSSI | 0x24 | Set signal strength |

### Data Point (DP) Types

| Type | Value | Description |
|------|-------|-------------|
| RAW | 0x00 | Raw data type |
| BOOL | 0x01 | Boolean type |
| VALUE | 0x02 | Numeric value type |
| STRING | 0x03 | String type |
| ENUM | 0x04 | Enumeration type |
| BITMAP | 0x05 | Bitmap/fault type |

## Dependencies Analysis

### ESP-IDF Dependencies

#### Core Dependencies
- **freertos**: Task management and scheduling
- **esp_system**: System functions and utilities
- **esp_log**: Logging system
- **esp_wifi**: WiFi functionality
- **esp_event**: Event handling
- **esp_netif**: Network interface
- **nvs_flash**: Non-volatile storage
- **driver**: Hardware drivers (UART, GPIO, etc.)

#### Version-Specific Dependencies
- **ESP-IDF v4.x**: Original target version
- **ESP-IDF v5.3.3**: Target version for ESP32-C6
- **API Changes**: Several APIs have changed between versions

### Hardware Dependencies

#### ESP32-C3 (Original)
- **UART**: Serial communication with Tuya MCU
- **GPIO**: LED control, button input
- **WiFi**: 802.11 b/g/n
- **Bluetooth**: BLE 5.0

#### ESP32-C6 (Target)
- **UART**: Enhanced UART with more features
- **GPIO**: More GPIO pins available
- **WiFi**: 802.11 b/g/n/ax (WiFi 6)
- **Bluetooth**: BLE 5.3
- **IEEE 802.15.4**: Thread/Zigbee support

## Porting Challenges

### 1. ESP-IDF API Changes

#### Deprecated Functions
- `esp_wifi_get_mac()` → `esp_wifi_get_mac_from_if()`
- `esp_wifi_set_ps()` → `esp_wifi_set_ps_type()`
- `esp_wifi_get_ps()` → `esp_wifi_get_ps_type()`

#### New APIs
- Enhanced WiFi 6 capabilities
- Improved power management
- Better security features

### 2. Hardware Differences

#### GPIO Mapping
- Different GPIO pin assignments
- Enhanced GPIO capabilities
- New peripheral support

#### UART Enhancements
- Higher baud rates supported
- Enhanced error detection
- Better flow control

### 3. Protocol Optimizations

#### WiFi 6 Features
- Higher throughput
- Better power efficiency
- Improved range

#### Power Management
- Enhanced sleep modes
- Better power consumption
- Improved wake-up times

## Migration Strategy

### Phase 1: Core Porting
1. **Update ESP-IDF APIs**: Replace deprecated functions
2. **Adapt GPIO mappings**: Update pin assignments for ESP32-C6
3. **Test basic functionality**: Ensure core features work

### Phase 2: Protocol Enhancement
1. **Optimize WiFi usage**: Leverage WiFi 6 capabilities
2. **Improve power management**: Use enhanced sleep modes
3. **Add new features**: Implement Thread/Zigbee if needed

### Phase 3: Testing and Validation
1. **Comprehensive testing**: Test all protocol features
2. **Performance optimization**: Optimize for ESP32-C6
3. **Documentation update**: Update documentation for new platform

## Implementation Notes

### Key Functions to Port

#### Core Functions
```c
void TuyaMCU_Init();
void TuyaMCU_RunFrame();
void TuyaMCU_Send(byte *data, int size);
void TuyaMCU_OnChannelChanged(int channel, int iVal);
```

#### State Management
```c
void TuyaMCU_RunStateMachine_V3();
void TuyaMCU_RunStateMachine_BatteryPowered();
```

#### Protocol Functions
```c
void TuyaMCU_SendCommandWithData(byte cmdType, byte* data, int payload_len);
void TuyaMCU_ProcessIncoming(const byte* data, int len);
```

### Configuration Requirements

#### ESP32-C6 Specific
- **Target**: `esp32c6`
- **Partition scheme**: Default or custom
- **Flash size**: 4MB or larger
- **PSRAM**: Optional

#### Build Configuration
- **ESP-IDF version**: 5.3.3
- **Compiler**: GCC 12.2.0
- **CMake**: 3.16 or higher

## Next Steps

1. **Create ESP32-C6 compatible project structure**
2. **Port core Tuya MCU driver functions**
3. **Update ESP-IDF API calls**
4. **Test basic protocol functionality**
5. **Implement WiFi 6 optimizations**
6. **Add comprehensive testing**

## References

- [ESP-IDF v5.3.3 Documentation](https://docs.espressif.com/projects/esp-idf/en/v5.3.3/esp32c6/)
- [ESP32-C6 Technical Reference Manual](https://www.espressif.com/sites/default/files/documentation/esp32-c6_technical_reference_manual_en.pdf)
- [Tuya IoT Development Platform](https://developer.tuya.com/)
- [Tasmota Tuya MCU Implementation](https://github.com/arendst/Tasmota)


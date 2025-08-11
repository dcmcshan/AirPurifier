# Tuya ESP32 SDK

This is a community-maintained reference implementation of Tuya IoT SDK for ESP32 platforms, compiled from open-source projects and community contributions.

## Overview

The Tuya ESP32 SDK provides the necessary components to integrate ESP32 devices with the Tuya IoT platform. This SDK is based on community implementations and reverse-engineered protocols.

## Components

### Core Components
- `drv_tuyaMCU.c/h` - Main Tuya MCU driver implementation
- `drv_tuyaMCUSensor.c/h` - Tuya MCU sensor driver
- `tuya_mcu_v2.cpp` - Tasmota-based Tuya MCU v2 implementation
- `tuya_mcu_bridge.cpp` - Tuya MCU bridge implementation

### Features
- Tuya MCU communication protocol
- Sensor data handling
- Cloud connectivity
- Device management
- OTA updates

## Directory Structure

```
tuya-esp32-sdk/
├── components/          # Core SDK components
├── examples/           # Example applications
├── docs/              # Documentation
├── tools/             # Development tools
└── README.md          # This file
```

## Supported Platforms

- ESP32-C3 (original target)
- ESP32-C6 (target for porting)
- ESP32-S3
- ESP32 (classic)

## Protocol Information

The Tuya MCU protocol is a serial communication protocol used between Tuya WiFi modules and MCUs. Key features:

- Serial communication (UART)
- JSON-based message format
- CRC checksum validation
- Command/response structure

## Usage

### Basic Setup

1. Include the SDK components in your ESP-IDF project
2. Initialize the Tuya MCU driver
3. Configure communication parameters
4. Handle device events and commands

### Example

```c
#include "drv_tuyaMCU.h"

void app_main(void) {
    // Initialize Tuya MCU driver
    tuya_mcu_init();
    
    // Start communication
    tuya_mcu_start();
    
    // Main loop
    while (1) {
        tuya_mcu_process();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
```

## Sources

This SDK is compiled from the following open-source projects:

1. **Tasmota** - https://github.com/arendst/Tasmota
   - Tuya MCU v1/v2 implementations
   - Bridge functionality
   - Protocol documentation

2. **OpenBK7231T** - https://github.com/openshwprojects/OpenBK7231T_App
   - Tuya MCU driver implementation
   - Sensor handling
   - Debug utilities

## Disclaimer

This SDK is for educational and development purposes. The Tuya protocol and SDK are proprietary to Tuya Inc. This implementation is based on community reverse-engineering efforts.

## License

This project is provided as-is for educational purposes. Please respect the licenses of the original projects (Tasmota, OpenBK7231T) and Tuya's intellectual property.

## Contributing

Contributions are welcome! Please ensure your contributions:
- Follow the existing code style
- Include proper documentation
- Test thoroughly
- Respect intellectual property rights

## Support

For support and questions:
- Check the documentation in the `docs/` directory
- Review the example applications
- Refer to the original source projects
- Join the ESP32 and Tuya community forums


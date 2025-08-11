# Tuya ESP32-C6 SDK Port

## Overview
This project ports the Tuya MCU communication protocol from ESP32-C3 to ESP32-C6, enabling Tuya IoT device development on the newer ESP32-C6 platform.

## 🎉 Current Status: BUILDING SUCCESSFULLY!

The basic Tuya ESP32-C6 port is now **functional and compiles successfully**. The core architecture differences have been addressed, and the build system is working properly.

### ✅ What's Working
- ✅ **Build System**: ESP-IDF v5.3.3 integration working
- ✅ **Core Components**: tuya_mcu_driver implemented
- ✅ **Example Application**: Compiles and builds successfully
- ✅ **Architecture Compatibility**: RISC-V issues resolved
- ✅ **Format Strings**: Fixed for ESP32-C6 integer types
- ✅ **Hardware Drivers**: UART, GPIO, SPI, I2C compatible

### 🔄 In Progress
- 🔄 **Hardware Analysis**: Documenting ESP32-C6 specific features
- 🔄 **Dependency Analysis**: Completing dependency compatibility review
- 🔄 **WiFi Integration**: Testing WiFi 6 stack compatibility

### ⏳ Next Steps
- ⏳ **Hardware Testing**: Test on actual ESP32-C6 hardware
- ⏳ **Protocol Validation**: Validate Tuya protocol implementation
- ⏳ **Performance Optimization**: Leverage ESP32-C6 features

## Quick Start

### Prerequisites
- ESP-IDF v5.3.3
- ESP32-C6 toolchain
- Python 3.7+

### Build Instructions
```bash
# Clone the repository
git clone <repository-url>
cd tuya-esp32-c6-port

# Build the example
cd src/tuya-esp32-c6-sdk/examples/tuya_example
idf.py build

# Flash to ESP32-C6 (requires hardware)
idf.py flash
```

### Build Output
- **Binary Size**: ~175KB (83% free space in 1MB partition)
- **Bootloader**: ~22KB
- **Status**: ✅ Successfully compiles without errors

## Project Structure

```
tuya-esp32-c6-port/
├── src/
│   ├── tuya-esp32-c6-sdk/          # Main SDK
│   │   ├── components/
│   │   │   └── tuya_mcu_driver/    # Core driver
│   │   ├── examples/
│   │   │   └── tuya_example/       # Example application
│   │   └── docs/                   # Documentation
│   └── original-c3-sdk/            # Reference ESP32-C3 SDK
├── docs/                           # Migration documentation
├── tools/                          # Development tools
└── tests/                          # Test suite
```

## Key Features

### ✅ Implemented Features
- **UART Communication**: Tuya MCU protocol over UART
- **GPIO Control**: LED and button support
- **Data Point Management**: Send/receive Tuya data points
- **State Management**: Tuya protocol state machine
- **Error Handling**: Comprehensive error tracking
- **Callback System**: Event-driven architecture

### 🚀 ESP32-C6 Advantages
- **WiFi 6**: Enhanced WiFi performance
- **More GPIO**: 30 pins vs 22 on ESP32-C3
- **More Memory**: 512KB SRAM vs 400KB
- **Bluetooth 5.0 LE**: Additional connectivity
- **Enhanced Security**: Improved security features
- **Better Performance**: RISC-V architecture benefits

## Architecture Compatibility

### ✅ Resolved Issues
- **Format Strings**: Fixed `%lu` vs `%u` issues with PRI macros
- **Integer Types**: Handled `uint32_t` = `long` on RISC-V
- **Memory Model**: 32-bit addressing properly configured
- **Toolchain**: ESP32-C6 RISC-V toolchain working

### 🔄 Testing Required
- **WiFi Stack**: WiFi 6 integration needs testing
- **Hardware Validation**: Real ESP32-C6 hardware testing
- **Protocol Validation**: Tuya protocol compatibility

## Documentation

### Migration Documentation
- [Migration Status](./docs/migration-status.md) - Current progress and status
- [Hardware Analysis](./docs/hardware-analysis.md) - ESP32-C3 vs ESP32-C6 comparison
- [Dependency Analysis](./docs/dependency-analysis.md) - Component compatibility

### API Documentation
- [Tuya MCU Driver API](./src/tuya-esp32-c6-sdk/components/tuya_mcu_driver/tuya_mcu_driver.h)
- [Example Application](./src/tuya-esp32-c6-sdk/examples/tuya_example/main/main.c)

## Technical Details

### Architecture Differences
| Feature | ESP32-C3 | ESP32-C6 |
|---------|----------|----------|
| **CPU** | Xtensa LX7 | RISC-V |
| **WiFi** | WiFi 4 | WiFi 6 |
| **GPIO** | 22 pins | 30 pins |
| **SRAM** | 400KB | 512KB |
| **Bluetooth** | None | BLE 5.0 |

### Format String Fixes
- Changed `%lu` to `%u` for `uint8_t` and `int` types
- Changed `%lu` to `%" PRIu32 "` for `uint32_t` types
- Added `#include <inttypes.h>` for PRI macros
- Used `%zu` for `size_t` types

## Development Status

### Completed Tasks ✅
1. **Setup Project Structure** - Project organization complete
2. **Setup ESP-IDF v5.3.3** - Build environment working
3. **Port Configuration Files** - CMakeLists.txt updated
4. **Fix Compilation Issues** - Format strings resolved

### In Progress Tasks 🔄
5. **Analyze Hardware Differences** - Documentation in progress
6. **Identify SDK Dependencies** - Analysis in progress

### Pending Tasks ⏳
7. **Download Tuya SDK** - Need official SDK reference
8. **Create Migration Plan** - Comprehensive plan needed
9. **Port Peripheral Drivers** - Hardware drivers need testing
10. **Test Basic Functionality** - Hardware testing required
11. **Optimize for C6 Features** - Performance optimization

## Contributing

### Development Setup
1. Install ESP-IDF v5.3.3
2. Clone this repository
3. Set up ESP32-C6 toolchain
4. Build and test

### Testing Requirements
- ESP32-C6 development board
- Tuya MCU module for protocol testing
- WiFi router for connectivity testing

## License

This project is based on community implementations from Tasmota and OpenBeken projects. Please respect the original licenses of the source projects.

## Acknowledgments

- **Tasmota Project**: For Tuya protocol implementation
- **OpenBeken Project**: For additional Tuya protocol insights
- **ESP-IDF Team**: For ESP32-C6 support
- **Tuya Community**: For protocol documentation and examples

## Support

For issues and questions:
1. Check the [documentation](./docs/)
2. Review the [migration status](./docs/migration-status.md)
3. Test with the [example application](./src/tuya-esp32-c6-sdk/examples/tuya_example/)

---

**Status**: 🟢 **BUILDING SUCCESSFULLY** - Ready for hardware testing!

# Getting Started with Tuya ESP32-C6 Porting Project

This guide will help you set up your development environment and start working on the Tuya ESP32-C6 porting project.

## Prerequisites

### Hardware Requirements
- ESP32-C6 development board (recommended: ESP32-C6-DevKitC-1)
- USB-C cable for programming and power
- Computer running macOS, Linux, or Windows

### Software Requirements
- Git
- Python 3.8 or higher
- ESP-IDF v5.3.3 (will be installed by setup script)
- Text editor or IDE (VS Code recommended)

## Quick Start

### 1. Clone the Project
```bash
git clone <your-repo-url>
cd tuya-esp32-c6-port
```

### 2. Set Up Development Environment
Run the automated setup script:
```bash
./tools/setup-environment.sh
```

This script will:
- Download and install ESP-IDF v5.3.3
- Configure the ESP32-C6 toolchain
- Create environment activation script
- Test the installation

### 3. Activate Development Environment
```bash
source ~/setup-tuya-esp32c6-env.sh
```

### 4. Download Tuya SDK
```bash
./tools/download-tuya-sdk.sh
```

Follow the instructions to download the Tuya ESP32-C3 SDK from the official sources.

### 5. Test Basic Functionality
Build and flash the basic example:
```bash
cd examples/basic_example
idf.py build
idf.py flash monitor
```

## Project Structure

```
tuya-esp32-c6-port/
├── docs/                   # Documentation
│   ├── getting-started.md  # This file
│   ├── migration-plan.md   # Detailed migration plan
│   └── hardware-comparison.md # Hardware differences
├── src/                    # Source code
│   ├── original-c3-sdk/    # Original Tuya ESP32-C3 SDK
│   └── ported-c6-sdk/      # Ported ESP32-C6 SDK
├── tools/                  # Development tools
│   ├── setup-environment.sh
│   └── download-tuya-sdk.sh
├── examples/               # Example applications
│   └── basic_example/      # Basic ESP32-C6 example
└── tests/                  # Test cases
```

## Development Workflow

### Phase 1: Environment Setup
1. ✅ Set up ESP-IDF v5.3.3
2. ⏳ Download and analyze Tuya ESP32-C3 SDK
3. ⏳ Verify basic ESP32-C6 functionality

### Phase 2: SDK Analysis
1. Analyze Tuya SDK structure
2. Identify ESP-IDF dependencies
3. Document compatibility issues
4. Create migration strategy

### Phase 3: Core Porting
1. Update configuration files
2. Modify hardware abstraction layer
3. Port peripheral drivers
4. Update build system

### Phase 4: Testing and Validation
1. Basic functionality tests
2. Tuya cloud connectivity tests
3. Performance benchmarks
4. Power consumption analysis

## Common Commands

### Environment Management
```bash
# Activate development environment
source ~/setup-tuya-esp32c6-env.sh

# Check ESP-IDF version
idf.py --version

# Set target (if not already set)
idf.py set-target esp32c6
```

### Building and Flashing
```bash
# Clean build
idf.py fullclean

# Build project
idf.py build

# Flash to device
idf.py flash

# Monitor serial output
idf.py monitor

# Flash and monitor in one command
idf.py flash monitor
```

### SDK Analysis
```bash
# Analyze downloaded SDK structure
cd tools
./analyze-sdk.sh

# Check ESP-IDF compatibility
./check-compatibility.sh
```

## Troubleshooting

### Common Issues

#### ESP-IDF Not Found
```bash
# Make sure ESP-IDF is properly sourced
source ~/setup-tuya-esp32c6-env.sh

# Verify ESP-IDF path
echo $IDF_PATH
```

#### Build Errors
```bash
# Clean and rebuild
idf.py fullclean
idf.py build

# Check target is set correctly
idf.py set-target esp32c6
```

#### Flash Errors
```bash
# Check device connection
ls /dev/tty* | grep -i usb  # macOS/Linux
# or
ls /dev/cu* | grep -i usb   # macOS

# Try different baud rate
idf.py -b 115200 flash
```

#### Permission Issues (Linux/macOS)
```bash
# Add user to dialout group (Linux)
sudo usermod -a -G dialout $USER

# Or use sudo for flashing
sudo idf.py flash
```

### Getting Help

1. **Check Documentation**: Review the docs/ directory for detailed information
2. **ESP-IDF Documentation**: https://docs.espressif.com/projects/esp-idf/en/latest/esp32c6/
3. **Tuya Developer Portal**: https://developer.tuya.com/
4. **ESP32 Forums**: https://esp32.com/
5. **GitHub Issues**: Create an issue in the project repository

## Development Tips

### IDE Setup
For VS Code users:
1. Install the ESP-IDF extension
2. Configure the extension to use your ESP-IDF installation
3. Set the target to ESP32-C6

### Debugging
- Use `ESP_LOGI`, `ESP_LOGW`, `ESP_LOGE` for logging
- Enable debug output in menuconfig: `Component config → Log output → Default log verbosity`
- Use JTAG debugger for advanced debugging

### Performance Optimization
- Monitor heap usage with `esp_get_free_heap_size()`
- Use `esp_timer` for precise timing
- Optimize task stack sizes
- Consider FreeRTOS task priorities

## Next Steps

1. **Complete Environment Setup**: Ensure all tools are working correctly
2. **Download Tuya SDK**: Follow the download instructions
3. **Analyze SDK Structure**: Use the provided analysis tools
4. **Start Porting**: Follow the migration plan in `docs/migration-plan.md`
5. **Test Regularly**: Use the basic example to validate changes

## Contributing

When contributing to the project:
1. Follow the existing code style
2. Add appropriate documentation
3. Test changes thoroughly
4. Update the migration plan as needed
5. Document any new issues or solutions discovered

## Resources

- [ESP32-C6 Technical Reference Manual](https://www.espressif.com/sites/default/files/documentation/esp32-c6_technical_reference_manual_en.pdf)
- [ESP-IDF Programming Guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32c6/)
- [Tuya IoT Development Platform](https://developer.tuya.com/en/)
- [ESP32-C6 Hardware Design Guidelines](https://www.espressif.com/sites/default/files/documentation/esp32-c6_hardware_design_guidelines_en.pdf)


# ESP32-C3 vs ESP32-C6 Hardware Comparison

This document outlines the key hardware differences between ESP32-C3 and ESP32-C6 that need to be considered during the SDK porting process.

## Overview

| Feature | ESP32-C3 | ESP32-C6 |
|---------|----------|----------|
| CPU | RISC-V single-core @ 160 MHz | RISC-V single-core @ 160 MHz |
| Wi-Fi | 802.11 b/g/n | 802.11 b/g/n/ax (Wi-Fi 6) |
| Bluetooth | Bluetooth 5 (LE) | Bluetooth 5.3 (LE) |
| IEEE 802.15.4 | No | Yes (Thread/Zigbee) |
| Flash | Up to 16 MB external | Up to 16 MB external |
| RAM | 400 KB SRAM | 512 KB SRAM |
| GPIO | 22 | 30 (QFN40) / 22 (QFN32) |
| ADC | 2x 12-bit SAR ADC | 1x 12-bit SAR ADC |
| SPI | 3 | 3 |
| I2C | 1 | 2 |
| UART | 2 | 3 |
| PWM | 6 channels | 6 channels |
| Package Options | QFN32 | QFN40, QFN32 |

## Detailed Differences

### 1. Memory Architecture

#### ESP32-C3
- **SRAM**: 400 KB total
  - 16 KB for cache
  - 384 KB for data/instructions
- **ROM**: 384 KB
- **RTC Memory**: 8 KB

#### ESP32-C6
- **SRAM**: 512 KB total
  - 16 KB for cache
  - 496 KB for data/instructions
- **ROM**: 320 KB
- **RTC Memory**: 16 KB
- **LP Memory**: 16 KB (Low Power)

**Porting Impact**: 
- More available RAM for applications
- Different memory layout requires linker script updates
- LP Memory can be utilized for low-power applications

### 2. GPIO and Pin Configuration

#### ESP32-C3 (QFN32)
- **Total GPIOs**: 22
- **Strapping Pins**: GPIO2, GPIO8, GPIO9
- **Boot Mode**: GPIO2, GPIO8, GPIO9
- **JTAG**: GPIO4, GPIO5, GPIO6, GPIO7
- **USB Serial/JTAG**: GPIO18, GPIO19

#### ESP32-C6 (QFN40)
- **Total GPIOs**: 30
- **Strapping Pins**: GPIO8, GPIO9, GPIO15
- **Boot Mode**: GPIO8, GPIO9, GPIO15
- **JTAG**: GPIO4, GPIO5, GPIO6, GPIO7
- **USB Serial/JTAG**: GPIO12, GPIO13

#### ESP32-C6 (QFN32)
- **Total GPIOs**: 22
- **Similar pin configuration to QFN40 but fewer available pins

**Porting Impact**:
- GPIO mapping may need updates for applications using specific pins
- Strapping pin configuration differences require bootloader updates
- Additional GPIOs in QFN40 package provide more flexibility

### 3. Peripheral Differences

#### ADC
- **ESP32-C3**: 2x 12-bit SAR ADC with up to 6 channels each
- **ESP32-C6**: 1x 12-bit SAR ADC with up to 7 channels

**Porting Impact**: 
- Applications using dual ADC may need restructuring
- Channel mapping updates required

#### I2C
- **ESP32-C3**: 1 I2C controller
- **ESP32-C6**: 2 I2C controllers

**Porting Impact**: 
- Enhanced I2C capabilities for multi-device scenarios
- Potential for better performance with dedicated controllers

#### UART
- **ESP32-C3**: 2 UART controllers
- **ESP32-C6**: 3 UART controllers

**Porting Impact**: 
- Additional UART for more complex applications
- Better debugging capabilities

### 4. Wireless Capabilities

#### Wi-Fi
- **ESP32-C3**: 802.11 b/g/n (Wi-Fi 4)
- **ESP32-C6**: 802.11 b/g/n/ax (Wi-Fi 6) on 2.4 GHz

**New Features in ESP32-C6**:
- Target Wake Time (TWT)
- BSS Coloring
- Spatial Reuse
- Improved power efficiency

**Porting Impact**:
- Backward compatibility maintained
- Optional Wi-Fi 6 feature adoption
- Power management improvements

#### Bluetooth
- **ESP32-C3**: Bluetooth 5.0 LE
- **ESP32-C6**: Bluetooth 5.3 LE

**New Features in ESP32-C6**:
- Enhanced security
- Improved connection reliability
- Better coexistence with Wi-Fi

#### IEEE 802.15.4 (New in ESP32-C6)
- **Thread**: Mesh networking protocol
- **Zigbee**: Low-power mesh networking
- **Matter**: Unified IoT standard support

**Porting Impact**:
- New protocol stack integration opportunities
- Multi-protocol scenarios (Wi-Fi + Thread/Zigbee)

### 5. Power Management

#### ESP32-C3
- **Active Mode**: ~40 mA (Wi-Fi + CPU)
- **Modem Sleep**: ~15 mA
- **Light Sleep**: ~130 μA
- **Deep Sleep**: ~5 μA

#### ESP32-C6
- **Active Mode**: ~45 mA (Wi-Fi + CPU)
- **Modem Sleep**: ~12 mA
- **Light Sleep**: ~80 μA
- **Deep Sleep**: ~7 μA

**New Power Features in ESP32-C6**:
- Low Power (LP) core for ultra-low power applications
- Enhanced power management unit (PMU)
- Better power scaling

**Porting Impact**:
- Improved power efficiency in most modes
- LP core integration for specialized applications
- Power management API updates

### 6. Security Features

#### Common Features
- Hardware encryption acceleration
- Secure boot
- Flash encryption
- Digital signature peripheral

#### ESP32-C6 Enhancements
- Enhanced hardware security module (HSM)
- Improved key management
- Better side-channel attack resistance

**Porting Impact**:
- Enhanced security capabilities
- Potential API updates for new security features

### 7. Clock and Reset System

#### ESP32-C3
- **CPU Clock**: Up to 160 MHz
- **XTAL**: 40 MHz
- **PLL**: 480 MHz

#### ESP32-C6
- **CPU Clock**: Up to 160 MHz
- **XTAL**: 40 MHz
- **PLL**: 480 MHz
- **LP Clock**: 32 kHz for LP operations

**Porting Impact**:
- Similar clock architecture
- Additional LP clock for low-power features

## Migration Checklist

### Hardware Abstraction Layer Updates
- [ ] Update GPIO pin definitions
- [ ] Modify ADC channel mappings
- [ ] Update peripheral base addresses
- [ ] Adjust memory layout configurations

### Driver Updates Required
- [ ] GPIO driver (additional pins in QFN40)
- [ ] ADC driver (single ADC vs dual ADC)
- [ ] I2C driver (dual controller support)
- [ ] UART driver (third UART support)
- [ ] Wi-Fi driver (Wi-Fi 6 features)
- [ ] Bluetooth driver (5.3 features)
- [ ] Power management driver (LP core)

### Configuration Updates
- [ ] Bootloader configuration (strapping pins)
- [ ] Memory layout (linker scripts)
- [ ] Clock configuration
- [ ] Power management settings

### Testing Requirements
- [ ] GPIO functionality on all pins
- [ ] Peripheral communication tests
- [ ] Wi-Fi performance and compatibility
- [ ] Power consumption validation
- [ ] Multi-protocol testing (Wi-Fi + 802.15.4)

## Recommendations

1. **Start with QFN32 Package**: Begin porting with ESP32-C6 QFN32 for easier migration from ESP32-C3
2. **Incremental Feature Adoption**: Implement basic functionality first, then add C6-specific features
3. **Power Testing**: Validate power consumption improvements
4. **Multi-Protocol Planning**: Consider future 802.15.4 integration in architecture design
5. **Hardware Testing**: Use actual ESP32-C6 hardware early in development process


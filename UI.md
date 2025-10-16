# AirPurifier UI Design Document

## Overview

This document describes the user interface design for the AirPurifier device. The device features a 256x64 pixel monochrome OLED display with two physical buttons for user interaction. All display elements use white text and graphics on a black background for optimal contrast and readability.

## Hardware Specifications

- **Display**: 256x64 pixel monochrome OLED screen
- **Buttons**: 
  - Power On/Off button
  - Fan Speed control button
- **Display Technology**: Monochrome OLED (black background, white text and graphics)

## User Interface Design

### Physical Controls

1. **Power Button**
   - Function: Toggle device on/off
   - Location: Left side of device
   - Behavior: Single press to toggle power state

2. **Fan Speed Button**
   - Function: Cycle through fan speed levels (1-5)
   - Location: Right side of device
   - Behavior: Press to cycle through speed levels, wraps around from 5 to 1

### Display Screens

#### Startup Screen
The device displays a startup screen when powered on:

![Startup Screen](ui_images/startup_screen_preview.png)

**Startup Screen Features:**
- Device name "AirPurifier" in large text
- "Starting up..." status message
- Version information
- Clean, minimal design with white text on black background

#### Runtime Screen
The main operational screen displays air quality and fan status:

![Runtime Screen Example](ui_images/runtime_good_aqi_preview.png)

**Runtime Screen Features:**
- **AQI Display**: Large Air Quality Index value centered in white text
- **AQI Status**: Air quality status text centered below AQI value
- **Fan Speed**: Volume control style bars showing current speed level (1-5)
- **WiFi Status**: Signal strength indicator in top right corner
- **AQI Status Text**: 
  - "Good": AQI 0-50
  - "Moderate": AQI 51-100
  - "Unhealthy": AQI 101-150
  - "Hazardous": AQI 151+

## Visual Design Examples

### Startup Screen
![Startup Screen](ui_images/startup_screen_preview.png)

### Runtime Screens

#### Good Air Quality (AQI: 25)
![Good AQI Runtime](ui_images/runtime_good_aqi_preview.png)

#### Moderate Air Quality (AQI: 75)
![Moderate AQI Runtime](ui_images/runtime_moderate_aqi_preview.png)

#### Unhealthy Air Quality (AQI: 120)
![Unhealthy AQI Runtime](ui_images/runtime_unhealthy_aqi_preview.png)

#### Hazardous Air Quality (AQI: 180)
![Hazardous AQI Runtime](ui_images/runtime_hazardous_aqi_preview.png)

## User Interaction Flow

```plantuml
@startuml
!theme plain
skinparam backgroundColor #FFFFFF
skinparam defaultFontColor #000000

state "Device Off" as off
state "Startup Screen" as startup
state "Runtime Screen" as runtime
state "Fan Speed Change" as fanchange

off --> startup : Power Button
startup --> runtime : Ready
runtime --> off : Power Button Hold
runtime --> fanchange : Fan Button
fanchange --> runtime : Updated

@enduml
```

## Display Layout Specifications

### Startup Screen Layout
```
┌─────────────────────────────────────────────────────────┐
│                    AirPurifier                         │
│                  Starting up...                        │
│                       v1.0                             │
└─────────────────────────────────────────────────────────┘
```

### Runtime Screen Layout
```
┌─────────────────────────────────────────────────────────┐
│                    AQI: 45                    📶       │
│                     Good                               │
│                                    ████░               │
│                                                         │
└─────────────────────────────────────────────────────────┘
```

## Technical Implementation Notes

### Display Driver
- 256x64 pixel resolution
- Monochrome OLED display (white text on black background)
- I2C communication protocol
- Refresh rate: 30 FPS for smooth operation

### Button Handling
- Debounced input handling (50ms debounce time)
- Interrupt-driven button detection
- Long press detection for power off (2+ seconds)

### AQI Calculation
- Real-time air quality sensor data processing
- 1-minute rolling average for display stability
- Text-based status indicators based on EPA AQI standards

### Fan Speed Control
- 5 discrete speed levels (1-5)
- Volume control style bars showing current level
- Progressive bar heights indicate speed intensity
- Clean visual representation without text labels

## Future Enhancements

1. **Additional Display Modes**
   - Filter replacement reminder
   - WiFi connection status
   - Timer settings

2. **Enhanced Visual Elements**
   - Animated fan speed indicator
   - Progress bars for filter life
   - Status icons for different modes

3. **User Customization**
   - Brightness adjustment
   - Display timeout settings
   - AQI threshold customization

## Conclusion

This UI design provides a clean, intuitive interface for the AirPurifier device. The 256x64 display efficiently presents essential information while maintaining readability and user-friendly operation through simple two-button control.
# Kroki Test Document

This document tests the Kroki integration for PlantUML diagrams.

## Simple Sequence Diagram

```plantuml
@startuml
Alice -> Bob: Hello
Bob -> Alice: Hi there!
@enduml
```

## AirPurifier State Diagram

```plantuml
@startuml
!theme plain
skinparam backgroundColor #000000
skinparam defaultFontColor #FFFFFF

state "Device Off" as off
state "Startup Screen" as startup
state "Runtime Screen" as runtime
state "Fan Speed Change" as fanchange

off --> startup : Power Button Press
startup --> runtime : Initialization Complete
runtime --> off : Power Button Press (Hold)
runtime --> fanchange : Fan Speed Button Press
fanchange --> runtime : Display Updated

note right of startup : Shows "AirPurifier"\n"Starting up..."\n"v1.0"
note right of runtime : Shows AQI value,\nfan speed, and\nstatus indicators
note right of fanchange : Cycles through\nfan speeds 1-5

@enduml
```

## Class Diagram Example

```plantuml
@startuml
class AirPurifier {
  - display: OLED
  - fan: FanController
  - sensor: AQISensor
  + powerOn()
  + powerOff()
  + setFanSpeed(level: int)
  + getAQI(): int
}

class OLED {
  - width: 256
  - height: 64
  + showStartup()
  + showRuntime(aqi: int, fanSpeed: int)
}

class FanController {
  - currentSpeed: int
  + setSpeed(level: int)
  + getSpeed(): int
}

AirPurifier --> OLED : uses
AirPurifier --> FanController : controls
@enduml
```

## Activity Diagram

```plantuml
@startuml
!theme plain
start
:Power Button Pressed;
:Initialize Display;
:Show Startup Screen;
:Initialize Sensors;
:Initialize Fan Controller;
:Show Runtime Screen;
repeat
  :Read AQI Sensor;
  :Update Display;
  if (Fan Speed Button?) then (yes)
    :Increment Fan Speed;
    :Update Fan Controller;
    :Update Display;
  else (no)
  endif
repeat while (Power Button?) is (not pressed)
:Shutdown;
stop
@enduml
```

## Test Results

If you can see the diagrams above rendered as images (not code blocks), then Kroki is working correctly!

### VSCode Setup

To enable Kroki in VSCode:

1. Install "Markdown Preview Enhanced" extension
2. Open Settings (Cmd+,)
3. Search for "markdown-preview-enhanced.plantumlServer"
4. Set to: `https://kroki.io/plantuml/svg/`
5. Open this file and preview (Cmd+Shift+V)

### Alternative: Use Kroki Extension

Install the "Kroki" extension for direct diagram editing and preview.
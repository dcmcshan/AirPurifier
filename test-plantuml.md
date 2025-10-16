# PlantUML Test

This is a test to verify PlantUML rendering is working.

## Simple Diagram

```plantuml
@startuml
Alice -> Bob: Hello
Bob --> Alice: Hi there!
@enduml
```

## AirPurifier Test Diagram

```plantuml
@startuml
!theme plain
skinparam backgroundColor #000000
skinparam defaultFontColor #FFFFFF

rectangle "Test Display" as display

note top of display
AQI: 45
Fan: 2
Good
end note

@enduml
```

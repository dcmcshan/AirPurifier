# Air Purifier Specifications

## JB Target Specifications

| Feature | JB Target Specs |
|---------|----------------|
| Coverage Area | 400-500 sq. ft |
| CADR | 400 m³/h |
| Max Noise | 54 dB(A) |
| Dust/AQI Sensor | Yes |
| No. of Filters | 3 in 1 (Prefilter, HEPA, Active Carbon) |
| HEPA Filter | H13 |
| Filter Life | 1 Year |
| Dimension in mm | 498 x 338 x 175 |
| Weight | NA |

## Competitive Products Comparison

| Feature | Qubo Q500 | Philips Series 2000i | Mi Air Purifier 4 |
|---------|-----------|---------------------|-------------------|
| Coverage Area | 500 sq. ft. | 420 sq. ft. | 300-500 sq. ft |
| CADR | 350 m³/h | 380 m³/h | 400 m³/h |
| Max Noise | 55 dB(A) | 54 dB(A) | 64 dB(A) |
| Dust/AQI Sensor | Yes | Yes | Yes |
| No. of Filters | 4 in 1 (Pre-filter, HEPA 13, Activated Carbon, Silver Nanoparticle Coating) | 3 in 1 (Prefilter, HEPA, Active Carbon) | 3 in 1 (Primary, Xiaomi's High Efficiency Filter, activated carbon) |
| HEPA Filter | H13 | NaNoprotect™ TRUE HEPA Filter (Extra-thick) | Non HEPA - Xiaomi's own filter |
| Filter Life | Upto 9,000 hrs (~1 Year) | 3 Years | 1 Year |
| Dimension in mm | 240×240×538.48 | 330×330×652 | 250×250×555 |
| Weight | 4 Kg | 6.4 Kg | 5.6 Kg |

## Key Observations

### JB Target vs Competition
- **CADR**: JB target (400 m³/h) matches Mi Air Purifier 4 and exceeds Qubo Q500 (350 m³/h)
- **Noise Level**: JB target (54 dB(A)) matches Philips Series 2000i, better than Mi Air Purifier 4 (64 dB(A))
- **Coverage Area**: JB target (400-500 sq. ft) is competitive with all three models
- **Filter System**: JB target uses standard 3-in-1 system, while Qubo Q500 offers 4-in-1 with silver nanoparticle coating
- **HEPA Standard**: JB target H13 matches Qubo Q500, while Philips uses proprietary Nanoprotect™ and Mi uses non-HEPA proprietary filter

### Competitive Advantages
1. **Qubo Q500**: Best filter system (4-in-1 with silver nanoparticles), compact design
2. **Philips Series 2000i**: Longest filter life (3 years), excellent noise performance
3. **Mi Air Purifier 4**: Highest CADR (400 m³/h), competitive pricing

### JB Target Positioning
- Competitive CADR performance
- Standard noise levels
- Standard filter system
- Compact dimensions compared to Philips and Mi models
- 1-year filter life (standard for most models)

## Bill of Materials (BOM) - Factory Evaluation

**Document:** KB200 Air Purifier BOM (Evaluate) 2025.07.24  
**Annual Sales Volume:** 50,000 units

### Key Components (to be filled from factory BOM)

| Component Category | Description | Quantity | Unit Cost | Total Cost |
|-------------------|-------------|----------|-----------|------------|
| **Electronics** | | | | |
| MCU/Controller | | | | |
| Sensors | | | | |
| Display/UI | | | | |
| Power Supply | | | | |
| **Mechanical** | | | | |
| Fan/Motor | | | | |
| Housing/Chassis | | | | |
| Filters | | | | |
| **Other** | | | | |
| Packaging | | | | |
| Assembly | | | | |

### Cost Analysis
- **Total BOM Cost:** $[To be filled]
- **Target Retail Price:** $[To be filled]
- **Gross Margin:** [To be filled]%
- **Manufacturing Cost:** $[To be filled]

### Notes
- BOM based on 50,000 unit annual volume
- Factory evaluation dated July 24, 2025
- Component costs may vary based on volume and supplier negotiations

## Fan Control Analysis

### Current BOM Specification
- **Fan Type**: 24V fan with control circuits
- **Control Method**: External control circuit required
- **Power Supply**: 24V power supply needed

### Proposed Alternative: 12V 4-Wire Fan with ESP32-C6 Direct Control

#### ESP32-C6 PWM Capabilities
- **PWM Channels**: 6 channels available
- **Frequency Range**: Up to 40 MHz
- **Resolution**: 16-bit resolution
- **GPIO Pins**: 30 pins available (QFN40 package)

#### 4-Wire Fan Pin Configuration
| Pin | Function | ESP32-C6 Connection | Notes |
|-----|----------|-------------------|-------|
| 1 | VCC (12V) | 12V Power Supply | Direct connection |
| 2 | GND | GND | Common ground |
| 3 | PWM Control | GPIO (PWM output) | Speed control signal |
| 4 | TACH/RPM | GPIO (input) | Fan speed feedback |

#### Advantages of 12V 4-Wire Fan
1. **Direct ESP32-C6 Control**: No external control circuit needed
2. **Lower Power Supply**: 12V vs 24V reduces power supply complexity
3. **Speed Feedback**: TACH signal provides real-time RPM monitoring
4. **Cost Reduction**: Eliminates external control circuit cost
5. **Simplified Design**: Fewer components, smaller PCB footprint

#### ESP32-C6 Implementation
```c
// Example ESP32-C6 4-wire fan control
#define FAN_PWM_GPIO    GPIO_NUM_4  // PWM control pin
#define FAN_TACH_GPIO   GPIO_NUM_5  // TACH feedback pin
#define FAN_PWM_CHANNEL 0           // PWM channel

// PWM configuration for fan control
ledc_timer_config_t ledc_timer = {
    .speed_mode = LEDC_LOW_SPEED_MODE,
    .duty_resolution = LEDC_TIMER_13_BIT,
    .timer_num = LEDC_TIMER_0,
    .freq_hz = 25000,  // 25kHz typical for 4-wire fans
    .clk_cfg = LEDC_AUTO_CLK,
};
```

#### Cost Comparison
| Component | 24V Fan + Control | 12V 4-Wire Fan | Savings |
|-----------|------------------|----------------|---------|
| Fan | $[To be filled] | $[To be filled] | - |
| Control Circuit | $[To be filled] | $0 | $[To be filled] |
| Power Supply | 24V supply | 12V supply | $[To be filled] |
| **Total** | $[To be filled] | $[To be filled] | $[To be filled] |

#### Technical Considerations
1. **PWM Frequency**: 4-wire fans typically use 25kHz PWM
2. **TACH Signal**: Usually 2 pulses per revolution
3. **Power Requirements**: Verify 12V fan meets airflow requirements
4. **Noise Profile**: 12V fans may have different noise characteristics
5. **Availability**: Confirm 12V 4-wire fan availability at volume

#### Recommendation
- **Prototype Phase**: Test both 24V and 12V 4-wire fan options
- **Cost Analysis**: Compare total system cost including power supplies
- **Performance Validation**: Ensure 12V fan meets airflow and noise specs
- **Supply Chain**: Verify 12V 4-wire fan availability for 50k unit volume

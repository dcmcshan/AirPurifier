# ESP32-C6 Dual Protocol Demo: Tuya + Matter/Thread

## 🎯 Overview

This demo showcases a **dual-protocol architecture** that supports both:
1. **Tuya HTTP API** - For immediate cloud connectivity and Tuya ecosystem integration
2. **Matter/Thread** - For future multi-ecosystem support (Apple, Google, Amazon, Samsung)

## 🏗️ Architecture

```
ESP32-C6
├── Device Control Layer
│   ├── GPIO Management (LED, Button, Fan, Sensors)
│   ├── State Management
│   └── Data Collection
├── Protocol Layer
│   ├── Tuya Protocol (Active)
│   │   ├── HTTP Client
│   │   ├── Data Point Management
│   │   └── Cloud Communication
│   └── Matter Protocol (Placeholder)
│       ├── Matter Device Implementation
│       ├── Thread Network Stack
│       └── Multi-Ecosystem Support
└── Hardware Layer
    ├── WiFi Connectivity
    ├── GPIO Control
    └── Sensor Interface
```

## 🔧 Key Features

### **Dual Protocol Support**
- **Modular Design**: Easy to enable/disable protocols
- **Unified Interface**: Common API for both protocols
- **Independent Operation**: Protocols can run simultaneously

### **Device Simulation**
- **LED Control**: Toggle via button press
- **Fan Control**: Simulated fan with speed control
- **Temperature Sensor**: Simulated temperature readings
- **Air Quality**: Simulated AQI measurements

### **Protocol Management**
- **Tuya Protocol**: Full HTTP API integration
- **Matter Protocol**: Placeholder for future implementation
- **Event-Driven**: Uses FreeRTOS event groups for coordination

## 📋 Hardware Requirements

### **Required Components**
- ESP32-C6 development board
- LED (GPIO 8)
- Push button (GPIO 9)
- Fan control (GPIO 10)
- Temperature sensor (GPIO 11)

### **Optional Components**
- Thread border router (for Matter/Thread testing)
- Additional sensors (PM2.5, humidity, etc.)

## 🚀 Getting Started

### **1. Build the Project**
```bash
cd tuya-esp32-c6-port/examples/dual_protocol_demo
idf.py build
```

### **2. Configure WiFi**
Edit `main/main.c` and update:
```c
#define WIFI_SSID       "Your_WiFi_SSID"
#define WIFI_PASSWORD   "Your_WiFi_Password"
```

### **3. Configure Tuya Credentials**
Update your Tuya credentials:
```c
#define TUYA_ACCESS_ID     "your_access_id"
#define TUYA_ACCESS_SECRET "your_access_secret"
#define TUYA_PROJECT_CODE  "your_project_code"
```

### **4. Flash and Monitor**
```bash
idf.py flash -p /dev/cu.usbmodem1101
idf.py monitor -p /dev/cu.usbmodem1101 --monitor-baud 115200
```

## 🔄 Protocol Selection

### **Enable/Disable Protocols**
```c
#define ENABLE_TUYA_PROTOCOL    1   // Enable Tuya protocol
#define ENABLE_MATTER_PROTOCOL  0   // Disable Matter protocol (placeholder)
```

### **Adding New Protocols**
1. Implement the protocol interface functions
2. Add to `protocol_interfaces[]` array
3. Create protocol task
4. Update event group bits

## 📊 Data Flow

### **Device → Protocols**
```
Button Press → Device State Update → JSON Data → Both Protocols
```

### **Protocols → Device**
```
Tuya Cloud → Tuya Protocol → Device Control
Matter App → Matter Protocol → Device Control
```

## 🔌 Protocol Interface

### **Common Interface Functions**
```c
typedef struct {
    esp_err_t (*init)(void);
    esp_err_t (*connect)(void);
    esp_err_t (*disconnect)(void);
    esp_err_t (*send_data)(const char* data);
    esp_err_t (*receive_data)(char* data, size_t len);
    bool (*is_connected)(void);
} protocol_interface_t;
```

### **Data Format**
```json
{
    "led": true,
    "fan": false,
    "fan_speed": 3,
    "temp": 24.5,
    "aqi": 75
}
```

## 🎮 Usage

### **Button Functions**
- **Single Press**: Toggle LED and send state to both protocols
- **Long Press**: (Future) Switch between protocols

### **LED Indicators**
- **Solid ON**: Device ready, protocols connected
- **Blinking**: Protocol connection in progress
- **Off**: Device error or disconnected

### **Serial Output**
```
🚀 Starting ESP32-C6 Dual Protocol Demo
🔧 Initializing Tuya Protocol
🌐 Connecting to Tuya Cloud...
✅ Tuya Protocol Connected (Status: 200)
🔘 Button pressed - Toggling protocols
📤 Tuya: Sending data: {"led":true,"fan":false,"fan_speed":0,"temp":24.5,"aqi":75}
📤 Matter: Sending data (Placeholder): {"led":true,"fan":false,"fan_speed":0,"temp":24.5,"aqi":75}
```

## 🔮 Future Enhancements

### **Matter/Thread Implementation**
1. **Matter SDK Integration**: Add official Matter SDK
2. **Thread Network**: Implement Thread border router functionality
3. **Device Certification**: Matter device certification process

### **Advanced Features**
1. **Protocol Switching**: Runtime protocol selection
2. **Data Synchronization**: Sync state between protocols
3. **OTA Updates**: Over-the-air firmware updates
4. **Security**: Enhanced security for both protocols

### **Hardware Integration**
1. **Real Sensors**: Replace simulated sensors
2. **Fan Control**: PWM-based fan speed control
3. **Display**: Add OLED/LCD display for status
4. **Enclosure**: 3D printed case design

## 🛠️ Development

### **Adding New Protocols**
1. Create protocol implementation file
2. Implement interface functions
3. Add to protocol table
4. Create protocol task
5. Update documentation

### **Testing**
1. **Unit Tests**: Individual protocol testing
2. **Integration Tests**: Multi-protocol testing
3. **Hardware Tests**: Real device testing
4. **Cloud Tests**: Tuya cloud integration testing

## 📚 Resources

### **ESP32-C6**
- [ESP32-C6 Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-c6_datasheet_en.pdf)
- [ESP-IDF Programming Guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32c6/)

### **Tuya**
- [Tuya IoT Platform](https://iot.tuya.com/)
- [Tuya API Documentation](https://developer.tuya.com/en/docs/cloud/)

### **Matter**
- [Matter Specification](https://csa-iot.org/developer-resources/specifications-downloads/)
- [Matter Development](https://github.com/project-chip/connectedhomeip)

### **Thread**
- [Thread Specification](https://www.threadgroup.org/specifications)
- [Thread Development](https://openthread.io/)

## 🤝 Contributing

1. Fork the repository
2. Create feature branch
3. Implement changes
4. Add tests
5. Submit pull request

## 📄 License

This project is licensed under the MIT License - see the LICENSE file for details.

## 🆘 Support

For issues and questions:
1. Check the documentation
2. Search existing issues
3. Create new issue with detailed description
4. Include hardware setup and error logs

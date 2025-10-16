# ESP32-C6 Real Matter Light

This is a **real Matter implementation** for the ESP32-C6 that creates a proper Matter light device discoverable by Alexa and other Matter controllers.

## Features

- ✅ **Real Matter Stack**: Uses the actual ESP-Matter SDK, not simulated
- ✅ **Proper Clusters**: Implements OnOff, LevelControl, ColorControl, and Identify clusters
- ✅ **Commissioning Codes**: Generates QR codes and manual codes for device commissioning
- ✅ **Alexa Discovery**: Fully discoverable by Amazon Echo devices
- ✅ **Voice Control**: Responds to Alexa voice commands
- ✅ **Hardware Control**: Controls LED, button, and fan GPIO pins
- ✅ **Thread Support**: Ready for Thread network (WiFi primary)

## Hardware Requirements

- ESP32-C6 development board
- LED connected to GPIO 8
- Button connected to GPIO 0 (with pull-up)
- Fan connected to GPIO 10 (optional)

## Matter Clusters Implemented

### OnOff Cluster
- **Attributes**: OnOff state
- **Commands**: Toggle, On, Off
- **Voice Commands**: "Alexa, turn on the light", "Alexa, turn off the light"

### LevelControl Cluster
- **Attributes**: CurrentLevel (0-254)
- **Commands**: Move to level, Move up/down
- **Voice Commands**: "Alexa, set brightness to 50%"

### ColorControl Cluster
- **Attributes**: CurrentHue, CurrentSaturation, ColorTemperatureMireds
- **Commands**: Move to hue/saturation, Move to color temperature
- **Voice Commands**: "Alexa, set color temperature to warm"

### Identify Cluster
- **Attributes**: IdentifyTime
- **Commands**: Identify
- **Behavior**: LED flashes during identification

## Commissioning Process

1. **Build and Flash**: The device will automatically open a commissioning window
2. **QR Code**: Use the Matter QR code displayed in the logs
3. **Manual Code**: Use the manual commissioning code if QR code is not available
4. **Alexa Discovery**: After commissioning, say "Alexa, discover devices"
5. **Voice Control**: Start using voice commands to control the light

## Building and Flashing

```bash
# Set up ESP-IDF environment
source /path/to/esp-idf/export.sh

# Set ESP-Matter path
export ESP_MATTER_PATH=/path/to/esp-matter

# Configure for ESP32-C6
idf.py set-target esp32c6

# Build the project
idf.py build

# Flash to device
idf.py -p /dev/cu.usbmodemXXXX flash

# Monitor output
idf.py -p /dev/cu.usbmodemXXXX monitor
```

## Commissioning Codes

When the device starts, it will display commissioning information in the logs:

```
Commissioning window opened
Use the Matter QR code or manual code to commission this device
```

The commissioning codes will be displayed in the serial monitor output.

## Alexa Voice Commands

After commissioning and discovery, you can use these voice commands:

- "Alexa, turn on the light"
- "Alexa, turn off the light"
- "Alexa, set brightness to 50%"
- "Alexa, set color temperature to warm"
- "Alexa, what's the status of the light?"

## Device Information

- **Device Type**: Extended Color Light
- **Vendor ID**: 0xFFF1 (Espressif)
- **Product ID**: 0x8000
- **Endpoint ID**: 1 (dynamically assigned)
- **Supported Protocols**: Matter over WiFi, Matter over Thread (ready)

## Troubleshooting

### Device Not Discovered by Alexa
1. Ensure commissioning was successful
2. Check that the device shows "Commissioning complete" in logs
3. Make sure your Echo device supports Matter
4. Try "Alexa, discover devices" again

### Commissioning Fails
1. Check WiFi connectivity
2. Ensure the commissioning window is still open
3. Verify the QR code or manual code is correct
4. Check that your phone/tablet supports Matter

### Build Errors
1. Ensure ESP-Matter is properly cloned and initialized
2. Check that ESP_MATTER_PATH is set correctly
3. Verify ESP-IDF version compatibility

## Next Steps

This implementation provides a solid foundation for:
- Adding more Matter clusters (Occupancy, Temperature, etc.)
- Implementing Tuya protocol alongside Matter
- Adding Thread network support
- Creating more complex device types

## License

This code is in the Public Domain (or CC0 licensed, at your option).



#!/bin/bash

# ESP-IDF Compatibility Checker
SDK_DIR="../src/original-c3-sdk"

echo "=== ESP-IDF Compatibility Check ==="
echo

# Check current ESP-IDF version
if [ -n "$IDF_PATH" ]; then
    echo "Current ESP-IDF Path: $IDF_PATH"
    if [ -f "$IDF_PATH/version.txt" ]; then
        echo "Current ESP-IDF Version: $(cat $IDF_PATH/version.txt)"
    fi
else
    echo "ESP-IDF not currently loaded"
    echo "Run: source ~/setup-tuya-esp32c6-env.sh"
fi

echo
echo "Checking for potential compatibility issues..."

# Check for deprecated APIs
echo "1. Deprecated API Usage:"
if [ -d "$SDK_DIR" ]; then
    # Common deprecated functions in ESP-IDF v5.x
    deprecated_apis=(
        "esp_wifi_set_country"
        "tcpip_adapter"
        "CONFIG_TCPIP_LWIP"
        "esp_event_loop_init"
        "system_event_t"
    )
    
    for api in "${deprecated_apis[@]}"; do
        count=$(grep -r "$api" "$SDK_DIR" 2>/dev/null | wc -l)
        if [ "$count" -gt 0 ]; then
            echo "  - $api: $count occurrences (may need updating)"
        fi
    done
else
    echo "  SDK directory not found for analysis"
fi

echo
echo "2. Build System Compatibility:"
cmake_files=$(find "$SDK_DIR" -name "CMakeLists.txt" 2>/dev/null | wc -l)
echo "  CMakeLists.txt files: $cmake_files"

if [ "$cmake_files" -gt 0 ]; then
    echo "  Checking for ESP-IDF v4.x patterns..."
    grep -r "COMPONENT_ADD_INCLUDEDIRS\|COMPONENT_SRCS" "$SDK_DIR" 2>/dev/null | head -3 || echo "  No v4.x patterns found"
fi

echo
echo "3. Target Configuration:"
if grep -r "CONFIG_IDF_TARGET_ESP32C3" "$SDK_DIR" 2>/dev/null; then
    echo "  ESP32-C3 specific configuration found"
else
    echo "  No ESP32-C3 specific configuration detected"
fi

echo
echo "Compatibility check complete."
echo "Review the output above for potential porting issues."

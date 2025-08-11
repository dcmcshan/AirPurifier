#!/bin/bash

# Tuya SDK Analysis Script
SDK_DIR="../src/original-c3-sdk"

echo "=== Tuya SDK Analysis ==="
echo

if [ ! -d "$SDK_DIR" ] || [ ! "$(ls -A $SDK_DIR)" ]; then
    echo "ERROR: SDK directory not found or empty: $SDK_DIR"
    exit 1
fi

echo "1. Directory Structure:"
find "$SDK_DIR" -type d | head -20

echo
echo "2. Source Files Count:"
echo "C files: $(find "$SDK_DIR" -name "*.c" | wc -l)"
echo "Header files: $(find "$SDK_DIR" -name "*.h" | wc -l)"
echo "CMake files: $(find "$SDK_DIR" -name "CMakeLists.txt" | wc -l)"

echo
echo "3. ESP-IDF Version Detection:"
grep -r "IDF_VER\|ESP_IDF_VERSION\|idf_component_register" "$SDK_DIR" 2>/dev/null | head -5 || echo "No clear ESP-IDF version indicators found"

echo
echo "4. Key Components:"
ls -la "$SDK_DIR" | grep -E "(component|example|tool|doc)"

echo
echo "5. Configuration Files:"
find "$SDK_DIR" -name "sdkconfig*" -o -name "Kconfig*" -o -name "menuconfig*"

echo
echo "6. Build System:"
if find "$SDK_DIR" -name "CMakeLists.txt" | grep -q .; then
    echo "Uses CMake build system"
elif find "$SDK_DIR" -name "Makefile" | grep -q .; then
    echo "Uses Make build system"
else
    echo "Build system unclear"
fi

echo
echo "Analysis complete. Check the output above for SDK structure."

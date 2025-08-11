#!/bin/bash

# Tuya ESP32 SDK Download Script
# This script helps download and organize the Tuya ESP32-C3 SDK for porting

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configuration
TUYA_SDK_DIR="../src/original-c3-sdk"
TUYA_DOCS_URL="https://developer.tuya.com/en/docs/iot/device-development/embedded-software-development/mcu-development-access/wifi-mcu-sdk/tuya-cloud-universal-serial-port-access-protocol?id=K9hhi0xxtn9cb"

print_status() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

check_prerequisites() {
    print_status "Checking prerequisites..."
    
    # Check if curl or wget is available
    if ! command -v curl &> /dev/null && ! command -v wget &> /dev/null; then
        print_error "Neither curl nor wget is available. Please install one of them."
        exit 1
    fi
    
    print_success "Prerequisites check passed"
}

create_directory_structure() {
    print_status "Creating directory structure..."
    
    mkdir -p "$TUYA_SDK_DIR"
    mkdir -p "$TUYA_SDK_DIR/components"
    mkdir -p "$TUYA_SDK_DIR/examples"
    mkdir -p "$TUYA_SDK_DIR/docs"
    mkdir -p "$TUYA_SDK_DIR/tools"
    
    print_success "Directory structure created"
}

download_instructions() {
    cat << EOF

================================================
Tuya ESP32 SDK Download Instructions
================================================

Since Tuya SDK requires registration and may have licensing terms,
this script cannot automatically download the SDK. Please follow
these steps to obtain the Tuya ESP32-C3 SDK:

1. Visit Tuya Developer Portal:
   https://developer.tuya.com/

2. Register for a developer account (if not already registered)

3. Navigate to the ESP32 SDK documentation:
   $TUYA_DOCS_URL

4. Download the appropriate SDK package for ESP32-C3

5. Extract the SDK to: $TUYA_SDK_DIR

Common SDK components to look for:
- tuya_iot_sdk/ (Core SDK)
- components/ (ESP-IDF components)
- examples/ (Example projects)
- tools/ (Build tools)
- docs/ (Documentation)

Alternative Sources:
- GitHub: Search for "tuya esp32" repositories
- Tuya Community: https://www.tuyacommunity.com/
- ESP32 Forums: Discussion threads about Tuya integration

================================================
Next Steps After Download:
================================================

1. Verify SDK structure:
   ./analyze-sdk.sh

2. Check ESP-IDF compatibility:
   ./check-compatibility.sh

3. Start porting process:
   Follow docs/migration-plan.md

EOF
}

analyze_existing_sdk() {
    if [ -d "$TUYA_SDK_DIR" ] && [ "$(ls -A $TUYA_SDK_DIR)" ]; then
        print_status "Found existing SDK files in $TUYA_SDK_DIR"
        print_status "Analyzing SDK structure..."
        
        echo
        echo "Directory structure:"
        find "$TUYA_SDK_DIR" -type d -maxdepth 2 | sort
        
        echo
        echo "Key files found:"
        find "$TUYA_SDK_DIR" -name "*.h" -o -name "*.c" -o -name "CMakeLists.txt" -o -name "Makefile" -o -name "sdkconfig*" | head -20
        
        echo
        echo "Potential ESP-IDF version indicators:"
        grep -r "IDF_VER\|ESP_IDF_VERSION" "$TUYA_SDK_DIR" 2>/dev/null | head -10 || true
        
        print_success "SDK analysis completed"
    else
        print_warning "No SDK files found in $TUYA_SDK_DIR"
        print_status "Please download the Tuya ESP32-C3 SDK first"
    fi
}

create_analysis_script() {
    cat > "analyze-sdk.sh" << 'EOF'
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
EOF

    chmod +x "analyze-sdk.sh"
    print_success "Created SDK analysis script: analyze-sdk.sh"
}

create_compatibility_checker() {
    cat > "check-compatibility.sh" << 'EOF'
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
EOF

    chmod +x "check-compatibility.sh"
    print_success "Created compatibility checker: check-compatibility.sh"
}

main() {
    echo "================================================"
    echo "Tuya ESP32 SDK Download Helper"
    echo "================================================"
    echo
    
    check_prerequisites
    create_directory_structure
    create_analysis_script
    create_compatibility_checker
    
    download_instructions
    
    # Check if SDK already exists
    analyze_existing_sdk
    
    echo
    print_success "Setup completed!"
    echo
    echo "Available scripts:"
    echo "  ./analyze-sdk.sh       - Analyze downloaded SDK structure"
    echo "  ./check-compatibility.sh - Check ESP-IDF compatibility"
    echo
    echo "After downloading the Tuya SDK, run the analysis script to proceed."
}

# Run main function
main "$@"


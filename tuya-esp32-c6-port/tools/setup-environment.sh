#!/bin/bash

# Tuya ESP32-C6 Development Environment Setup Script
# This script sets up the development environment for porting Tuya SDK to ESP32-C6

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configuration
ESP_IDF_VERSION="v5.3.3"
ESP_IDF_DIR="$HOME/esp-idf-${ESP_IDF_VERSION}"
TUYA_SDK_DIR="$HOME/tuya-esp32-sdk"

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
    
    # Check if git is installed
    if ! command -v git &> /dev/null; then
        print_error "Git is not installed. Please install Git and try again."
        exit 1
    fi
    
    # Check if python3 is installed
    if ! command -v python3 &> /dev/null; then
        print_error "Python3 is not installed. Please install Python3 and try again."
        exit 1
    fi
    
    # Check Python version (minimum 3.8)
    python_version=$(python3 -c "import sys; print(f'{sys.version_info.major}.{sys.version_info.minor}')")
    python_major=$(echo $python_version | cut -d. -f1)
    python_minor=$(echo $python_version | cut -d. -f2)
    
    if [ "$python_major" -lt 3 ] || ([ "$python_major" -eq 3 ] && [ "$python_minor" -lt 8 ]); then
        print_error "Python 3.8 or higher is required. Current version: $python_version"
        exit 1
    fi
    
    print_success "Prerequisites check passed"
}

install_esp_idf() {
    print_status "Installing ESP-IDF $ESP_IDF_VERSION..."
    
    if [ -d "$ESP_IDF_DIR" ]; then
        print_warning "ESP-IDF directory already exists at $ESP_IDF_DIR"
        read -p "Do you want to remove it and reinstall? (y/N): " -n 1 -r
        echo
        if [[ $REPLY =~ ^[Yy]$ ]]; then
            rm -rf "$ESP_IDF_DIR"
        else
            print_status "Skipping ESP-IDF installation"
            return 0
        fi
    fi
    
    # Clone ESP-IDF
    print_status "Cloning ESP-IDF repository..."
    git clone -b "$ESP_IDF_VERSION" --recursive https://github.com/espressif/esp-idf.git "$ESP_IDF_DIR"
    
    # Install ESP-IDF
    cd "$ESP_IDF_DIR"
    print_status "Installing ESP-IDF tools..."
    ./install.sh esp32c6
    
    print_success "ESP-IDF $ESP_IDF_VERSION installed successfully"
}

setup_tuya_sdk() {
    print_status "Setting up Tuya SDK workspace..."
    
    if [ ! -d "$TUYA_SDK_DIR" ]; then
        mkdir -p "$TUYA_SDK_DIR"
        print_status "Created Tuya SDK directory at $TUYA_SDK_DIR"
        print_warning "Please download the Tuya ESP32-C3 SDK and extract it to $TUYA_SDK_DIR"
    else
        print_status "Tuya SDK directory already exists at $TUYA_SDK_DIR"
    fi
}

create_environment_script() {
    print_status "Creating environment activation script..."
    
    cat > "$HOME/setup-tuya-esp32c6-env.sh" << EOF
#!/bin/bash
# Tuya ESP32-C6 Development Environment Activation Script

# Export ESP-IDF
export ESP_IDF_PATH="$ESP_IDF_DIR"
source "\$ESP_IDF_PATH/export.sh"

# Export Tuya SDK path
export TUYA_SDK_PATH="$TUYA_SDK_DIR"

# Set target to ESP32-C6
export IDF_TARGET=esp32c6

echo "Tuya ESP32-C6 development environment activated!"
echo "ESP-IDF Path: \$ESP_IDF_PATH"
echo "Tuya SDK Path: \$TUYA_SDK_PATH"
echo "Target: \$IDF_TARGET"
EOF
    
    chmod +x "$HOME/setup-tuya-esp32c6-env.sh"
    print_success "Environment script created at $HOME/setup-tuya-esp32c6-env.sh"
}

test_installation() {
    print_status "Testing ESP-IDF installation..."
    
    # Source ESP-IDF
    source "$ESP_IDF_DIR/export.sh"
    
    # Check if idf.py is available
    if ! command -v idf.py &> /dev/null; then
        print_error "idf.py not found. ESP-IDF installation may have failed."
        exit 1
    fi
    
    # Test with hello_world example
    cd "$ESP_IDF_DIR/examples/get-started/hello_world"
    idf.py set-target esp32c6
    idf.py build
    
    if [ $? -eq 0 ]; then
        print_success "ESP-IDF installation test passed"
    else
        print_error "ESP-IDF installation test failed"
        exit 1
    fi
}

main() {
    echo "================================================"
    echo "Tuya ESP32-C6 Development Environment Setup"
    echo "================================================"
    echo
    
    check_prerequisites
    install_esp_idf
    setup_tuya_sdk
    create_environment_script
    test_installation
    
    echo
    echo "================================================"
    print_success "Setup completed successfully!"
    echo "================================================"
    echo
    echo "To activate the development environment, run:"
    echo "  source $HOME/setup-tuya-esp32c6-env.sh"
    echo
    echo "Next steps:"
    echo "1. Download Tuya ESP32-C3 SDK to $TUYA_SDK_DIR"
    echo "2. Start porting process following the migration plan"
    echo "3. Test with ESP32-C6 hardware"
}

# Run main function
main "$@"

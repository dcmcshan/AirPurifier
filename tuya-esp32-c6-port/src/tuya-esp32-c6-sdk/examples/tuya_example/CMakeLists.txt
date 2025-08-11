# CMakeLists.txt for Tuya ESP32-C6 Example

cmake_minimum_required(VERSION 3.16)

# Set the target to ESP32-C6
set(IDF_TARGET esp32c6)

# Include ESP-IDF build system
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# Define the project
project(tuya_esp32_c6_example)

# Add the Tuya MCU driver component
set(EXTRA_COMPONENT_DIRS "../../components")

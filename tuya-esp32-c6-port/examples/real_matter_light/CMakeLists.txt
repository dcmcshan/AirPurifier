cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/tuya-esp32-c6-sdk/components
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../esp-matter/examples/common
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../esp-matter/device_hal
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../esp-matter/components
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(real_matter_light)



/*
 * Tuya MCU Driver for ESP32-C6
 * 
 * This is a port of the Tuya MCU communication protocol for ESP32-C6
 * based on community implementations and reverse-engineered protocols.
 * 
 * Copyright (c) 2024 - Community contributions from Tasmota and OpenBeken
 */

#ifndef TUYA_MCU_DRIVER_H
#define TUYA_MCU_DRIVER_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"

#ifdef __cplusplus
extern "C" {
#endif

// Configuration
#define TUYA_MAX_DP_COUNT          32
#define TUYA_MAX_STRING_SIZE       64
#define TUYA_BUFFER_SIZE           256
#define TUYA_MAX_PACKET_SIZE       512

// Tuya MCU Protocol Commands
#define TUYA_CMD_HEARTBEAT         0x00
#define TUYA_CMD_QUERY_PRODUCT     0x01
#define TUYA_CMD_MCU_CONF          0x02
#define TUYA_CMD_WIFI_STATE        0x03
#define TUYA_CMD_WIFI_RESET        0x04
#define TUYA_CMD_WIFI_SELECT       0x05
#define TUYA_CMD_SET_DP            0x06
#define TUYA_CMD_STATE             0x07
#define TUYA_CMD_QUERY_STATE       0x08
#define TUYA_CMD_SET_TIME          0x1C
#define TUYA_CMD_WEATHER_DATA      0x21
#define TUYA_CMD_SET_RSSI          0x24
#define TUYA_CMD_NETWORK_STATUS    0x2B

// Data Point Types
#define DP_TYPE_RAW                0x00
#define DP_TYPE_BOOL               0x01
#define DP_TYPE_VALUE              0x02
#define DP_TYPE_STRING             0x03
#define DP_TYPE_ENUM               0x04
#define DP_TYPE_BITMAP             0x05

// WiFi States
#define TUYA_WIFI_STATE_SMART_CONNECT_SETUP    0x00
#define TUYA_WIFI_STATE_AP_MODE                0x01
#define TUYA_WIFI_STATE_NOT_CONNECTED          0x02
#define TUYA_WIFI_STATE_CONNECTED_TO_ROUTER    0x03
#define TUYA_WIFI_STATE_CONNECTED_TO_CLOUD     0x04
#define TUYA_WIFI_STATE_LOW_POWER_MODE         0x05

// Tuya MCU State Machine States
typedef enum {
    TUYA_STATE_INIT = 0,
    TUYA_STATE_WAIT_ACK_INIT,
    TUYA_STATE_PRODUCT,
    TUYA_STATE_WAIT_ACK_PRODUCT,
    TUYA_STATE_WAIT_OPTIONAL_NEW_FEATURES,
    TUYA_STATE_CONF,
    TUYA_STATE_WAIT_ACK_CONF,
    TUYA_STATE_WIFI_STATE,
    TUYA_STATE_WAIT_ACK_WIFI,
    TUYA_STATE_QUERY_STATE,
    TUYA_STATE_WAIT_ACK_QUERY,
    TUYA_STATE_SEND_CMD,
    TUYA_STATE_WAIT_ACK_CMD,
    TUYA_STATE_SEND_HEARTBEAT,
    TUYA_STATE_WAIT_ACK_HEARTBEAT,
    TUYA_STATE_RUNNING
} tuya_state_t;

// Data Point Structure
typedef struct {
    uint8_t dp_id;
    uint8_t dp_type;
    uint8_t value_len;
    uint8_t value[TUYA_MAX_STRING_SIZE];
    bool received;
    bool to_set;
} tuya_dp_t;

// Tuya MCU Configuration
typedef struct {
    uart_port_t uart_num;
    int uart_tx_pin;
    int uart_rx_pin;
    int uart_baud_rate;
    int led_pin;
    int button_pin;
    bool low_power_mode;
    int heartbeat_interval;
    int timeout_ms;
} tuya_config_t;

// Tuya MCU Context
typedef struct {
    tuya_config_t config;
    tuya_state_t state;
    tuya_dp_t dps[TUYA_MAX_DP_COUNT];
    uint8_t dp_count;
    uint8_t buffer[TUYA_BUFFER_SIZE];
    int buffer_pos;
    uint32_t last_heartbeat;
    uint32_t last_byte_time;
    uint32_t error_count;
    uint32_t packet_count;
    bool wifi_connected;
    bool cloud_connected;
    TaskHandle_t task_handle;
    QueueHandle_t cmd_queue;
    bool running;
} tuya_context_t;

// Function Prototypes

/**
 * @brief Initialize Tuya MCU driver
 * 
 * @param config Configuration structure
 * @return esp_err_t ESP_OK on success, error code otherwise
 */
esp_err_t tuya_mcu_init(const tuya_config_t *config);

/**
 * @brief Deinitialize Tuya MCU driver
 * 
 * @return esp_err_t ESP_OK on success, error code otherwise
 */
esp_err_t tuya_mcu_deinit(void);

/**
 * @brief Start Tuya MCU communication
 * 
 * @return esp_err_t ESP_OK on success, error code otherwise
 */
esp_err_t tuya_mcu_start(void);

/**
 * @brief Stop Tuya MCU communication
 * 
 * @return esp_err_t ESP_OK on success, error code otherwise
 */
esp_err_t tuya_mcu_stop(void);

/**
 * @brief Send boolean data point
 * 
 * @param dp_id Data point ID
 * @param value Boolean value
 * @return esp_err_t ESP_OK on success, error code otherwise
 */
esp_err_t tuya_mcu_send_bool(uint8_t dp_id, bool value);

/**
 * @brief Send numeric data point
 * 
 * @param dp_id Data point ID
 * @param value Numeric value
 * @return esp_err_t ESP_OK on success, error code otherwise
 */
esp_err_t tuya_mcu_send_value(uint8_t dp_id, uint32_t value);

/**
 * @brief Send string data point
 * 
 * @param dp_id Data point ID
 * @param value String value
 * @return esp_err_t ESP_OK on success, error code otherwise
 */
esp_err_t tuya_mcu_send_string(uint8_t dp_id, const char *value);

/**
 * @brief Send enum data point
 * 
 * @param dp_id Data point ID
 * @param value Enum value
 * @return esp_err_t ESP_OK on success, error code otherwise
 */
esp_err_t tuya_mcu_send_enum(uint8_t dp_id, uint32_t value);

/**
 * @brief Send raw data point
 * 
 * @param dp_id Data point ID
 * @param data Raw data
 * @param len Data length
 * @return esp_err_t ESP_OK on success, error code otherwise
 */
esp_err_t tuya_mcu_send_raw(uint8_t dp_id, const uint8_t *data, size_t len);

/**
 * @brief Get data point value
 * 
 * @param dp_id Data point ID
 * @param value Pointer to store value
 * @param len Pointer to store value length
 * @return esp_err_t ESP_OK on success, error code otherwise
 */
esp_err_t tuya_mcu_get_dp(uint8_t dp_id, uint8_t *value, size_t *len);

/**
 * @brief Set WiFi state
 * 
 * @param state WiFi state
 * @return esp_err_t ESP_OK on success, error code otherwise
 */
esp_err_t tuya_mcu_set_wifi_state(uint8_t state);

/**
 * @brief Send heartbeat
 * 
 * @return esp_err_t ESP_OK on success, error code otherwise
 */
esp_err_t tuya_mcu_send_heartbeat(void);

/**
 * @brief Send time information
 * 
 * @param timestamp Unix timestamp
 * @return esp_err_t ESP_OK on success, error code otherwise
 */
esp_err_t tuya_mcu_send_time(uint32_t timestamp);

/**
 * @brief Send signal strength
 * 
 * @param rssi Signal strength in dBm
 * @return esp_err_t ESP_OK on success, error code otherwise
 */
esp_err_t tuya_mcu_send_rssi(int8_t rssi);

/**
 * @brief Get current state
 * 
 * @return tuya_state_t Current state
 */
tuya_state_t tuya_mcu_get_state(void);

/**
 * @brief Get error count
 * 
 * @return uint32_t Error count
 */
uint32_t tuya_mcu_get_error_count(void);

/**
 * @brief Get packet count
 * 
 * @return uint32_t Packet count
 */
uint32_t tuya_mcu_get_packet_count(void);

/**
 * @brief Check if WiFi is connected
 * 
 * @return true if connected, false otherwise
 */
bool tuya_mcu_is_wifi_connected(void);

/**
 * @brief Check if cloud is connected
 * 
 * @return true if connected, false otherwise
 */
bool tuya_mcu_is_cloud_connected(void);

// Callback function types
typedef void (*tuya_dp_callback_t)(uint8_t dp_id, uint8_t dp_type, const uint8_t *value, size_t len);
typedef void (*tuya_state_callback_t)(tuya_state_t state);
typedef void (*tuya_wifi_callback_t)(bool connected);

/**
 * @brief Set data point callback
 * 
 * @param callback Callback function
 */
void tuya_mcu_set_dp_callback(tuya_dp_callback_t callback);

/**
 * @brief Set state change callback
 * 
 * @param callback Callback function
 */
void tuya_mcu_set_state_callback(tuya_state_callback_t callback);

/**
 * @brief Set WiFi state callback
 * 
 * @param callback Callback function
 */
void tuya_mcu_set_wifi_callback(tuya_wifi_callback_t callback);

#ifdef __cplusplus
}
#endif

#endif // TUYA_MCU_DRIVER_H


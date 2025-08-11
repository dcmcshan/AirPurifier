/*
 * Tuya MCU Driver for ESP32-C6
 * 
 * This is a port of the Tuya MCU communication protocol for ESP32-C6
 * based on community implementations and reverse-engineered protocols.
 * 
 * Copyright (c) 2024 - Community contributions from Tasmota and OpenBeken
 */

#include "tuya_mcu_driver.h"
#include <string.h>
#include <stdio.h>
#include "esp_timer.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"

static const char *TAG = "TUYA_MCU";

// Global context
static tuya_context_t *g_tuya_ctx = NULL;

// Callback functions
static tuya_dp_callback_t g_dp_callback = NULL;
static tuya_state_callback_t g_state_callback = NULL;
static tuya_wifi_callback_t g_wifi_callback = NULL;

// Protocol constants
#define TUYA_HEADER_1    0x55
#define TUYA_HEADER_2    0xAA
#define TUYA_TIMEOUT_MS  1000
#define TUYA_HEARTBEAT_INTERVAL_MS 10000

// Command queue structure
typedef struct {
    uint8_t cmd;
    uint8_t data[TUYA_MAX_STRING_SIZE];
    size_t data_len;
} tuya_cmd_t;

// Forward declarations
static esp_err_t tuya_uart_init(const tuya_config_t *config);
static esp_err_t tuya_uart_deinit(void);
static esp_err_t tuya_send_packet(uint8_t cmd, const uint8_t *data, size_t len);
static esp_err_t tuya_process_packet(const uint8_t *data, size_t len);
static esp_err_t tuya_parse_dp(const uint8_t *data, size_t len);
static uint8_t tuya_calculate_crc(const uint8_t *data, size_t len);
static void tuya_task(void *pvParameters);
static void tuya_state_machine(void);
static esp_err_t tuya_send_ack(uint8_t cmd);

/**
 * @brief Initialize Tuya MCU driver
 */
esp_err_t tuya_mcu_init(const tuya_config_t *config)
{
    if (config == NULL) {
        ESP_LOGE(TAG, "Invalid configuration");
        return ESP_ERR_INVALID_ARG;
    }

    if (g_tuya_ctx != NULL) {
        ESP_LOGE(TAG, "Tuya MCU driver already initialized");
        return ESP_ERR_INVALID_STATE;
    }

    // Allocate context
    g_tuya_ctx = calloc(1, sizeof(tuya_context_t));
    if (g_tuya_ctx == NULL) {
        ESP_LOGE(TAG, "Failed to allocate context");
        return ESP_ERR_NO_MEM;
    }

    // Copy configuration
    memcpy(&g_tuya_ctx->config, config, sizeof(tuya_config_t));

    // Initialize UART
    esp_err_t ret = tuya_uart_init(config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize UART");
        free(g_tuya_ctx);
        g_tuya_ctx = NULL;
        return ret;
    }

    // Create command queue
    g_tuya_ctx->cmd_queue = xQueueCreate(10, sizeof(tuya_cmd_t));
    if (g_tuya_ctx->cmd_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create command queue");
        tuya_uart_deinit();
        free(g_tuya_ctx);
        g_tuya_ctx = NULL;
        return ESP_ERR_NO_MEM;
    }

    // Initialize state
    g_tuya_ctx->state = TUYA_STATE_INIT;
    g_tuya_ctx->dp_count = 0;
    g_tuya_ctx->buffer_pos = 0;
    g_tuya_ctx->last_heartbeat = 0;
    g_tuya_ctx->last_byte_time = 0;
    g_tuya_ctx->error_count = 0;
    g_tuya_ctx->packet_count = 0;
    g_tuya_ctx->wifi_connected = false;
    g_tuya_ctx->cloud_connected = false;
    g_tuya_ctx->running = false;

    ESP_LOGI(TAG, "Tuya MCU driver initialized successfully");
    return ESP_OK;
}

/**
 * @brief Deinitialize Tuya MCU driver
 */
esp_err_t tuya_mcu_deinit(void)
{
    if (g_tuya_ctx == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    // Stop communication
    tuya_mcu_stop();

    // Clean up
    if (g_tuya_ctx->cmd_queue != NULL) {
        vQueueDelete(g_tuya_ctx->cmd_queue);
    }

    tuya_uart_deinit();
    free(g_tuya_ctx);
    g_tuya_ctx = NULL;

    ESP_LOGI(TAG, "Tuya MCU driver deinitialized");
    return ESP_OK;
}

/**
 * @brief Start Tuya MCU communication
 */
esp_err_t tuya_mcu_start(void)
{
    if (g_tuya_ctx == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    if (g_tuya_ctx->running) {
        return ESP_ERR_INVALID_STATE;
    }

    // Create task
    BaseType_t ret = xTaskCreate(tuya_task, "tuya_task", 4096, NULL, 5, &g_tuya_ctx->task_handle);
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create task");
        return ESP_ERR_NO_MEM;
    }

    g_tuya_ctx->running = true;
    ESP_LOGI(TAG, "Tuya MCU communication started");
    return ESP_OK;
}

/**
 * @brief Stop Tuya MCU communication
 */
esp_err_t tuya_mcu_stop(void)
{
    if (g_tuya_ctx == NULL || !g_tuya_ctx->running) {
        return ESP_ERR_INVALID_STATE;
    }

    g_tuya_ctx->running = false;

    if (g_tuya_ctx->task_handle != NULL) {
        vTaskDelete(g_tuya_ctx->task_handle);
        g_tuya_ctx->task_handle = NULL;
    }

    ESP_LOGI(TAG, "Tuya MCU communication stopped");
    return ESP_OK;
}

/**
 * @brief Send boolean data point
 */
esp_err_t tuya_mcu_send_bool(uint8_t dp_id, bool value)
{
    uint8_t data[1];
    data[0] = value ? 1 : 0;
    return tuya_mcu_send_raw(dp_id, data, 1);
}

/**
 * @brief Send numeric data point
 */
esp_err_t tuya_mcu_send_value(uint8_t dp_id, uint32_t value)
{
    uint8_t data[4];
    data[0] = (value >> 24) & 0xFF;
    data[1] = (value >> 16) & 0xFF;
    data[2] = (value >> 8) & 0xFF;
    data[3] = value & 0xFF;
    return tuya_mcu_send_raw(dp_id, data, 4);
}

/**
 * @brief Send string data point
 */
esp_err_t tuya_mcu_send_string(uint8_t dp_id, const char *value)
{
    if (value == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    size_t len = strlen(value);
    if (len > TUYA_MAX_STRING_SIZE) {
        len = TUYA_MAX_STRING_SIZE;
    }
    return tuya_mcu_send_raw(dp_id, (const uint8_t *)value, len);
}

/**
 * @brief Send enum data point
 */
esp_err_t tuya_mcu_send_enum(uint8_t dp_id, uint32_t value)
{
    return tuya_mcu_send_value(dp_id, value);
}

/**
 * @brief Send raw data point
 */
esp_err_t tuya_mcu_send_raw(uint8_t dp_id, const uint8_t *data, size_t len)
{
    if (g_tuya_ctx == NULL || !g_tuya_ctx->running) {
        return ESP_ERR_INVALID_STATE;
    }

    if (data == NULL || len == 0 || len > TUYA_MAX_STRING_SIZE) {
        return ESP_ERR_INVALID_ARG;
    }

    // Find or create DP
    tuya_dp_t *dp = NULL;
    for (int i = 0; i < g_tuya_ctx->dp_count; i++) {
        if (g_tuya_ctx->dps[i].dp_id == dp_id) {
            dp = &g_tuya_ctx->dps[i];
            break;
        }
    }

    if (dp == NULL) {
        if (g_tuya_ctx->dp_count >= TUYA_MAX_DP_COUNT) {
            return ESP_ERR_NO_MEM;
        }
        dp = &g_tuya_ctx->dps[g_tuya_ctx->dp_count];
        dp->dp_id = dp_id;
        dp->dp_type = DP_TYPE_RAW;
        g_tuya_ctx->dp_count++;
    }

    // Check if value changed
    if (dp->value_len == len && memcmp(dp->value, data, len) == 0) {
        return ESP_OK; // No change
    }

    // Update value
    memcpy(dp->value, data, len);
    dp->value_len = len;
    dp->to_set = true;

    ESP_LOGD(TAG, "DP %d queued for sending", dp_id);
    return ESP_OK;
}

/**
 * @brief Get data point value
 */
esp_err_t tuya_mcu_get_dp(uint8_t dp_id, uint8_t *value, size_t *len)
{
    if (g_tuya_ctx == NULL || value == NULL || len == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    for (int i = 0; i < g_tuya_ctx->dp_count; i++) {
        if (g_tuya_ctx->dps[i].dp_id == dp_id) {
            memcpy(value, g_tuya_ctx->dps[i].value, g_tuya_ctx->dps[i].value_len);
            *len = g_tuya_ctx->dps[i].value_len;
            return ESP_OK;
        }
    }

    return ESP_ERR_NOT_FOUND;
}

/**
 * @brief Set WiFi state
 */
esp_err_t tuya_mcu_set_wifi_state(uint8_t state)
{
    if (g_tuya_ctx == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t data[1] = {state};
    return tuya_send_packet(TUYA_CMD_WIFI_STATE, data, 1);
}

/**
 * @brief Send heartbeat
 */
esp_err_t tuya_mcu_send_heartbeat(void)
{
    if (g_tuya_ctx == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    return tuya_send_packet(TUYA_CMD_HEARTBEAT, NULL, 0);
}

/**
 * @brief Send time information
 */
esp_err_t tuya_mcu_send_time(uint32_t timestamp)
{
    if (g_tuya_ctx == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t data[4];
    data[0] = (timestamp >> 24) & 0xFF;
    data[1] = (timestamp >> 16) & 0xFF;
    data[2] = (timestamp >> 8) & 0xFF;
    data[3] = timestamp & 0xFF;
    return tuya_send_packet(TUYA_CMD_SET_TIME, data, 4);
}

/**
 * @brief Send signal strength
 */
esp_err_t tuya_mcu_send_rssi(int8_t rssi)
{
    if (g_tuya_ctx == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t data[1] = {(uint8_t)rssi};
    return tuya_send_packet(TUYA_CMD_SET_RSSI, data, 1);
}

/**
 * @brief Get current state
 */
tuya_state_t tuya_mcu_get_state(void)
{
    if (g_tuya_ctx == NULL) {
        return TUYA_STATE_INIT;
    }
    return g_tuya_ctx->state;
}

/**
 * @brief Get error count
 */
uint32_t tuya_mcu_get_error_count(void)
{
    if (g_tuya_ctx == NULL) {
        return 0;
    }
    return g_tuya_ctx->error_count;
}

/**
 * @brief Get packet count
 */
uint32_t tuya_mcu_get_packet_count(void)
{
    if (g_tuya_ctx == NULL) {
        return 0;
    }
    return g_tuya_ctx->packet_count;
}

/**
 * @brief Check if WiFi is connected
 */
bool tuya_mcu_is_wifi_connected(void)
{
    if (g_tuya_ctx == NULL) {
        return false;
    }
    return g_tuya_ctx->wifi_connected;
}

/**
 * @brief Check if cloud is connected
 */
bool tuya_mcu_is_cloud_connected(void)
{
    if (g_tuya_ctx == NULL) {
        return false;
    }
    return g_tuya_ctx->cloud_connected;
}

/**
 * @brief Set data point callback
 */
void tuya_mcu_set_dp_callback(tuya_dp_callback_t callback)
{
    g_dp_callback = callback;
}

/**
 * @brief Set state change callback
 */
void tuya_mcu_set_state_callback(tuya_state_callback_t callback)
{
    g_state_callback = callback;
}

/**
 * @brief Set WiFi state callback
 */
void tuya_mcu_set_wifi_callback(tuya_wifi_callback_t callback)
{
    g_wifi_callback = callback;
}

// Private functions

/**
 * @brief Initialize UART
 */
static esp_err_t tuya_uart_init(const tuya_config_t *config)
{
    uart_config_t uart_config = {
        .baud_rate = config->uart_baud_rate,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    esp_err_t ret = uart_driver_install(config->uart_num, TUYA_BUFFER_SIZE * 2, 0, 0, NULL, 0);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = uart_param_config(config->uart_num, &uart_config);
    if (ret != ESP_OK) {
        uart_driver_delete(config->uart_num);
        return ret;
    }

    ret = uart_set_pin(config->uart_num, config->uart_tx_pin, config->uart_rx_pin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    if (ret != ESP_OK) {
        uart_driver_delete(config->uart_num);
        return ret;
    }

    return ESP_OK;
}

/**
 * @brief Deinitialize UART
 */
static esp_err_t tuya_uart_deinit(void)
{
    if (g_tuya_ctx == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    return uart_driver_delete(g_tuya_ctx->config.uart_num);
}

/**
 * @brief Send packet
 */
static esp_err_t tuya_send_packet(uint8_t cmd, const uint8_t *data, size_t len)
{
    if (g_tuya_ctx == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    if (len > TUYA_MAX_PACKET_SIZE - 6) { // Header(2) + Length(2) + Command(1) + CRC(1)
        return ESP_ERR_INVALID_SIZE;
    }

    uint8_t packet[TUYA_MAX_PACKET_SIZE];
    int pos = 0;

    // Header
    packet[pos++] = TUYA_HEADER_1;
    packet[pos++] = TUYA_HEADER_2;

    // Length
    packet[pos++] = (len + 1) & 0xFF; // +1 for command
    packet[pos++] = ((len + 1) >> 8) & 0xFF;

    // Command
    packet[pos++] = cmd;

    // Data
    if (data != NULL && len > 0) {
        memcpy(&packet[pos], data, len);
        pos += len;
    }

    // CRC
    packet[pos++] = tuya_calculate_crc(&packet[2], pos - 2);

    // Send packet
    int written = uart_write_bytes(g_tuya_ctx->config.uart_num, packet, pos);
    if (written != pos) {
        ESP_LOGE(TAG, "Failed to send packet");
        g_tuya_ctx->error_count++;
        return ESP_FAIL;
    }

    g_tuya_ctx->packet_count++;
    ESP_LOGD(TAG, "Sent packet: cmd=0x%02X, len=%d", cmd, len);
    return ESP_OK;
}

/**
 * @brief Process received packet
 */
static esp_err_t tuya_process_packet(const uint8_t *data, size_t len)
{
    if (data == NULL || len < 6) {
        return ESP_ERR_INVALID_ARG;
    }

    // Check header
    if (data[0] != TUYA_HEADER_1 || data[1] != TUYA_HEADER_2) {
        return ESP_ERR_INVALID_CRC;
    }

    // Check length
    uint16_t packet_len = data[2] | (data[3] << 8);
    if (packet_len + 6 != len) {
        return ESP_ERR_INVALID_SIZE;
    }

    // Check CRC
    uint8_t expected_crc = tuya_calculate_crc(&data[2], len - 4);
    if (expected_crc != data[len - 1]) {
        return ESP_ERR_INVALID_CRC;
    }

    uint8_t cmd = data[4];
    const uint8_t *payload = &data[5];
    size_t payload_len = packet_len - 1;

    ESP_LOGD(TAG, "Received packet: cmd=0x%02X, len=%d", cmd, payload_len);

    // Process command
    switch (cmd) {
        case TUYA_CMD_HEARTBEAT:
            tuya_send_ack(TUYA_CMD_HEARTBEAT);
            break;

        case TUYA_CMD_QUERY_PRODUCT:
            // Send product information
            {
                const char *product_info = "{\"p\":\"ESP32-C6\",\"v\":\"1.0.0\"}";
                tuya_send_packet(TUYA_CMD_QUERY_PRODUCT, (const uint8_t *)product_info, strlen(product_info));
            }
            break;

        case TUYA_CMD_STATE:
            tuya_parse_dp(payload, payload_len);
            break;

        case TUYA_CMD_WIFI_STATE:
            if (payload_len >= 1) {
                g_tuya_ctx->wifi_connected = (payload[0] >= TUYA_WIFI_STATE_CONNECTED_TO_ROUTER);
                if (g_wifi_callback != NULL) {
                    g_wifi_callback(g_tuya_ctx->wifi_connected);
                }
            }
            break;

        default:
            ESP_LOGW(TAG, "Unknown command: 0x%02X", cmd);
            break;
    }

    return ESP_OK;
}

/**
 * @brief Parse data point
 */
static esp_err_t tuya_parse_dp(const uint8_t *data, size_t len)
{
    if (data == NULL || len < 2) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t dp_id = data[0];
    uint8_t dp_type = data[1];
    const uint8_t *dp_data = &data[2];
    size_t dp_data_len = len - 2;

    ESP_LOGD(TAG, "DP: id=%d, type=%d, len=%d", dp_id, dp_type, dp_data_len);

    // Find or create DP
    tuya_dp_t *dp = NULL;
    for (int i = 0; i < g_tuya_ctx->dp_count; i++) {
        if (g_tuya_ctx->dps[i].dp_id == dp_id) {
            dp = &g_tuya_ctx->dps[i];
            break;
        }
    }

    if (dp == NULL) {
        if (g_tuya_ctx->dp_count >= TUYA_MAX_DP_COUNT) {
            return ESP_ERR_NO_MEM;
        }
        dp = &g_tuya_ctx->dps[g_tuya_ctx->dp_count];
        dp->dp_id = dp_id;
        g_tuya_ctx->dp_count++;
    }

    // Update DP
    dp->dp_type = dp_type;
    if (dp_data_len > TUYA_MAX_STRING_SIZE) {
        dp_data_len = TUYA_MAX_STRING_SIZE;
    }
    memcpy(dp->value, dp_data, dp_data_len);
    dp->value_len = dp_data_len;
    dp->received = true;

    // Call callback
    if (g_dp_callback != NULL) {
        g_dp_callback(dp_id, dp_type, dp_data, dp_data_len);
    }

    return ESP_OK;
}

/**
 * @brief Calculate CRC
 */
static uint8_t tuya_calculate_crc(const uint8_t *data, size_t len)
{
    uint8_t crc = 0;
    for (size_t i = 0; i < len; i++) {
        crc += data[i];
    }
    return crc;
}

/**
 * @brief Send acknowledgment
 */
static esp_err_t tuya_send_ack(uint8_t cmd)
{
    uint8_t data[1] = {0x00}; // Success
    return tuya_send_packet(cmd, data, 1);
}

/**
 * @brief Main task
 */
static void tuya_task(void *pvParameters)
{
    uint8_t rx_buffer[TUYA_BUFFER_SIZE];
    uint32_t last_time = esp_timer_get_time() / 1000;

    while (g_tuya_ctx->running) {
        uint32_t current_time = esp_timer_get_time() / 1000;

        // Read UART
        int len = uart_read_bytes(g_tuya_ctx->config.uart_num, rx_buffer, TUYA_BUFFER_SIZE, pdMS_TO_TICKS(10));
        if (len > 0) {
            // Process received data
            for (int i = 0; i < len; i++) {
                uint8_t byte = rx_buffer[i];
                g_tuya_ctx->last_byte_time = current_time;

                // Add to buffer
                if (g_tuya_ctx->buffer_pos < TUYA_BUFFER_SIZE) {
                    g_tuya_ctx->buffer[g_tuya_ctx->buffer_pos++] = byte;
                }

                // Check for packet completion
                if (g_tuya_ctx->buffer_pos >= 6) {
                    uint16_t packet_len = g_tuya_ctx->buffer[2] | (g_tuya_ctx->buffer[3] << 8);
                    if (g_tuya_ctx->buffer_pos >= packet_len + 6) {
                        // Process complete packet
                        tuya_process_packet(g_tuya_ctx->buffer, packet_len + 6);
                        g_tuya_ctx->buffer_pos = 0;
                    }
                }
            }
        }

        // State machine
        tuya_state_machine();

        // Heartbeat
        if (current_time - g_tuya_ctx->last_heartbeat >= TUYA_HEARTBEAT_INTERVAL_MS) {
            tuya_mcu_send_heartbeat();
            g_tuya_ctx->last_heartbeat = current_time;
        }

        // Timeout check
        if (g_tuya_ctx->buffer_pos > 0 && current_time - g_tuya_ctx->last_byte_time > TUYA_TIMEOUT_MS) {
            ESP_LOGW(TAG, "Packet timeout, resetting buffer");
            g_tuya_ctx->buffer_pos = 0;
            g_tuya_ctx->error_count++;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }

    vTaskDelete(NULL);
}

/**
 * @brief State machine
 */
static void tuya_state_machine(void)
{
    if (g_tuya_ctx == NULL) {
        return;
    }

    tuya_state_t old_state = g_tuya_ctx->state;

    switch (g_tuya_ctx->state) {
        case TUYA_STATE_INIT:
            // Send initial configuration
            tuya_send_packet(TUYA_CMD_MCU_CONF, NULL, 0);
            g_tuya_ctx->state = TUYA_STATE_WAIT_ACK_CONF;
            break;

        case TUYA_STATE_WAIT_ACK_CONF:
            // Wait for acknowledgment
            break;

        case TUYA_STATE_CONF:
            // Send WiFi state
            tuya_mcu_set_wifi_state(g_tuya_ctx->wifi_connected ? 
                TUYA_WIFI_STATE_CONNECTED_TO_ROUTER : TUYA_WIFI_STATE_NOT_CONNECTED);
            g_tuya_ctx->state = TUYA_STATE_WAIT_ACK_WIFI;
            break;

        case TUYA_STATE_WAIT_ACK_WIFI:
            // Wait for acknowledgment
            break;

        case TUYA_STATE_WIFI_STATE:
            // Query state
            tuya_send_packet(TUYA_CMD_QUERY_STATE, NULL, 0);
            g_tuya_ctx->state = TUYA_STATE_WAIT_ACK_QUERY;
            break;

        case TUYA_STATE_WAIT_ACK_QUERY:
            // Wait for acknowledgment
            break;

        case TUYA_STATE_QUERY_STATE:
            // Send heartbeat
            tuya_mcu_send_heartbeat();
            g_tuya_ctx->state = TUYA_STATE_WAIT_ACK_HEARTBEAT;
            break;

        case TUYA_STATE_WAIT_ACK_HEARTBEAT:
            // Wait for acknowledgment
            break;

        case TUYA_STATE_SEND_CMD:
            // Send queued commands
            tuya_cmd_t cmd;
            if (xQueueReceive(g_tuya_ctx->cmd_queue, &cmd, 0) == pdTRUE) {
                tuya_send_packet(cmd.cmd, cmd.data, cmd.data_len);
                g_tuya_ctx->state = TUYA_STATE_WAIT_ACK_CMD;
            }
            break;

        case TUYA_STATE_WAIT_ACK_CMD:
            // Wait for acknowledgment
            break;

        case TUYA_STATE_SEND_HEARTBEAT:
            // Send heartbeat
            tuya_mcu_send_heartbeat();
            g_tuya_ctx->state = TUYA_STATE_WAIT_ACK_HEARTBEAT;
            break;

        case TUYA_STATE_RUNNING:
            // Normal operation
            // Send queued DPs
            for (int i = 0; i < g_tuya_ctx->dp_count; i++) {
                if (g_tuya_ctx->dps[i].to_set) {
                    tuya_send_packet(TUYA_CMD_SET_DP, g_tuya_ctx->dps[i].value, g_tuya_ctx->dps[i].value_len);
                    g_tuya_ctx->dps[i].to_set = false;
                }
            }
            break;

        default:
            g_tuya_ctx->state = TUYA_STATE_INIT;
            break;
    }

    // State change callback
    if (old_state != g_tuya_ctx->state && g_state_callback != NULL) {
        g_state_callback(g_tuya_ctx->state);
    }
}


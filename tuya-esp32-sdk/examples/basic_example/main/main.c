/*
 * Tuya ESP32 Basic Example
 * 
 * This example demonstrates basic Tuya MCU protocol implementation
 * for ESP32 platforms.
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "cJSON.h"

// Include Tuya MCU driver
#include "drv_tuyaMCU.h"

static const char *TAG = "TUYA_EXAMPLE";

// UART configuration
#define UART_NUM UART_NUM_0
#define UART_TX_PIN GPIO_NUM_1
#define UART_RX_PIN GPIO_NUM_3
#define UART_BAUD_RATE 9600

// LED for status indication
#define STATUS_LED_PIN GPIO_NUM_2

// Tuya MCU state
typedef struct {
    bool connected;
    bool led_state;
    uint8_t brightness;
    char device_name[32];
} tuya_device_state_t;

static tuya_device_state_t device_state = {
    .connected = false,
    .led_state = false,
    .brightness = 50,
    .device_name = "ESP32_Tuya_Device"
};

// Task handles
static TaskHandle_t tuya_task_handle = NULL;
static QueueHandle_t tuya_command_queue = NULL;

// Command types
typedef enum {
    CMD_LED_TOGGLE,
    CMD_LED_SET,
    CMD_BRIGHTNESS_SET,
    CMD_STATUS_REPORT
} tuya_command_t;

typedef struct {
    tuya_command_t type;
    union {
        bool bool_value;
        uint8_t uint8_value;
    } data;
} tuya_command_msg_t;

/**
 * @brief Initialize UART for Tuya MCU communication
 */
static void uart_init_tuya(void)
{
    uart_config_t uart_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_APB,
    };
    
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM, 1024, 1024, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(UART_NUM, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(UART_NUM, UART_TX_PIN, UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    
    ESP_LOGI(TAG, "UART initialized for Tuya MCU communication");
}

/**
 * @brief Initialize GPIO
 */
static void gpio_init_tuya(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << STATUS_LED_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
    
    ESP_LOGI(TAG, "GPIO initialized");
}

/**
 * @brief Send Tuya MCU command
 */
static void tuya_send_command(uint8_t command, const char *data)
{
    uint8_t buffer[256];
    uint16_t len = 0;
    
    // Header: 0x55AA
    buffer[len++] = 0xAA;
    buffer[len++] = 0x55;
    
    // Length placeholder
    buffer[len++] = 0x00;
    buffer[len++] = 0x00;
    
    // Command
    buffer[len++] = command;
    
    // Data
    if (data) {
        uint8_t data_len = strlen(data);
        memcpy(&buffer[len], data, data_len);
        len += data_len;
    }
    
    // Update length
    uint16_t data_length = len - 4;
    buffer[2] = data_length & 0xFF;
    buffer[3] = (data_length >> 8) & 0xFF;
    
    // Calculate and add CRC
    uint8_t crc = 0;
    for (int i = 0; i < len; i++) {
        crc ^= buffer[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x07;
            } else {
                crc <<= 1;
            }
        }
    }
    buffer[len++] = crc;
    
    // Send via UART
    uart_write_bytes(UART_NUM, buffer, len);
    
    ESP_LOGI(TAG, "Sent command 0x%02X: %s", command, data ? data : "");
}

/**
 * @brief Send product information
 */
static void tuya_send_product_info(void)
{
    cJSON *json = cJSON_CreateObject();
    cJSON_AddStringToObject(json, "name", device_state.device_name);
    cJSON_AddStringToObject(json, "version", "1.0.0");
    cJSON_AddStringToObject(json, "protocol", "3.3");
    
    char *json_str = cJSON_Print(json);
    tuya_send_command(0x01, json_str); // PRODUCT_INFO
    
    free(json_str);
    cJSON_Delete(json);
}

/**
 * @brief Send state report
 */
static void tuya_send_state_report(void)
{
    cJSON *json = cJSON_CreateObject();
    cJSON *dps = cJSON_CreateObject();
    
    cJSON_AddBoolToObject(dps, "1", device_state.led_state);
    cJSON_AddNumberToObject(dps, "2", device_state.brightness);
    cJSON_AddStringToObject(dps, "3", device_state.device_name);
    
    cJSON_AddItemToObject(json, "dps", dps);
    
    char *json_str = cJSON_Print(json);
    tuya_send_command(0x07, json_str); // STATE
    
    free(json_str);
    cJSON_Delete(json);
}

/**
 * @brief Handle incoming Tuya commands
 */
static void tuya_handle_command(uint8_t command, const char *data)
{
    ESP_LOGI(TAG, "Received command 0x%02X: %s", command, data);
    
    switch (command) {
        case 0x00: // HEART_BEAT
            // Send heartbeat response
            tuya_send_command(0x00, "{\"status\":\"ok\"}");
            break;
            
        case 0x06: // CONTROL
            // Parse control command
            if (data) {
                cJSON *json = cJSON_Parse(data);
                if (json) {
                    cJSON *dps = cJSON_GetObjectItem(json, "dps");
                    if (dps) {
                        cJSON *dps_item = dps->child;
                        while (dps_item) {
                            int dps_id = atoi(dps_item->string);
                            
                            switch (dps_id) {
                                case 1: // LED control
                                    if (cJSON_IsBool(dps_item)) {
                                        device_state.led_state = cJSON_IsTrue(dps_item);
                                        gpio_set_level(STATUS_LED_PIN, device_state.led_state);
                                        ESP_LOGI(TAG, "LED set to %s", device_state.led_state ? "ON" : "OFF");
                                    }
                                    break;
                                    
                                case 2: // Brightness control
                                    if (cJSON_IsNumber(dps_item)) {
                                        device_state.brightness = (uint8_t)dps_item->valuedouble;
                                        ESP_LOGI(TAG, "Brightness set to %d", device_state.brightness);
                                    }
                                    break;
                            }
                            dps_item = dps_item->next;
                        }
                    }
                    cJSON_Delete(json);
                }
            }
            // Send state report back
            tuya_send_state_report();
            break;
            
        case 0x08: // STATE_QUERY
            tuya_send_state_report();
            break;
            
        default:
            ESP_LOGW(TAG, "Unknown command: 0x%02X", command);
            break;
    }
}

/**
 * @brief Tuya MCU communication task
 */
static void tuya_communication_task(void *pvParameters)
{
    uint8_t buffer[256];
    uint16_t buffer_len = 0;
    
    // Send initial product info
    tuya_send_product_info();
    vTaskDelay(pdMS_TO_TICKS(1000));
    
    // Start heartbeat
    tuya_send_command(0x00, "{\"status\":\"ok\"}");
    
    while (1) {
        // Read UART data
        int len = uart_read_bytes(UART_NUM, &buffer[buffer_len], sizeof(buffer) - buffer_len, pdMS_TO_TICKS(100));
        
        if (len > 0) {
            buffer_len += len;
            
            // Process complete messages
            while (buffer_len >= 6) {
                // Check for header
                if (buffer[0] == 0xAA && buffer[1] == 0x55) {
                    uint16_t msg_len = buffer[2] | (buffer[3] << 8);
                    uint16_t total_len = msg_len + 6; // header + length + command + data + crc
                    
                    if (buffer_len >= total_len) {
                        // Extract command and data
                        uint8_t command = buffer[4];
                        char *data = NULL;
                        
                        if (msg_len > 0) {
                            data = malloc(msg_len + 1);
                            memcpy(data, &buffer[5], msg_len);
                            data[msg_len] = '\0';
                        }
                        
                        // Handle command
                        tuya_handle_command(command, data);
                        
                        if (data) free(data);
                        
                        // Remove processed message from buffer
                        memmove(buffer, &buffer[total_len], buffer_len - total_len);
                        buffer_len -= total_len;
                    } else {
                        break; // Wait for more data
                    }
                } else {
                    // Invalid header, remove first byte
                    memmove(buffer, &buffer[1], buffer_len - 1);
                    buffer_len--;
                }
            }
        }
        
        // Send periodic heartbeat
        static uint32_t heartbeat_counter = 0;
        if (++heartbeat_counter >= 100) { // ~10 seconds
            tuya_send_command(0x00, "{\"status\":\"ok\"}");
            heartbeat_counter = 0;
        }
        
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

/**
 * @brief Command processing task
 */
static void command_processing_task(void *pvParameters)
{
    tuya_command_msg_t cmd_msg;
    
    while (1) {
        if (xQueueReceive(tuya_command_queue, &cmd_msg, portMAX_DELAY)) {
            switch (cmd_msg.type) {
                case CMD_LED_TOGGLE:
                    device_state.led_state = !device_state.led_state;
                    gpio_set_level(STATUS_LED_PIN, device_state.led_state);
                    tuya_send_state_report();
                    break;
                    
                case CMD_LED_SET:
                    device_state.led_state = cmd_msg.data.bool_value;
                    gpio_set_level(STATUS_LED_PIN, device_state.led_state);
                    tuya_send_state_report();
                    break;
                    
                case CMD_BRIGHTNESS_SET:
                    device_state.brightness = cmd_msg.data.uint8_value;
                    tuya_send_state_report();
                    break;
                    
                case CMD_STATUS_REPORT:
                    tuya_send_state_report();
                    break;
            }
        }
    }
}

/**
 * @brief Main application entry point
 */
void app_main(void)
{
    ESP_LOGI(TAG, "Starting Tuya ESP32 Example");
    
    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    // Initialize hardware
    uart_init_tuya();
    gpio_init_tuya();
    
    // Create command queue
    tuya_command_queue = xQueueCreate(10, sizeof(tuya_command_msg_t));
    
    // Create tasks
    xTaskCreate(tuya_communication_task, "tuya_comm", 4096, NULL, 5, &tuya_task_handle);
    xTaskCreate(command_processing_task, "cmd_proc", 2048, NULL, 4, NULL);
    
    ESP_LOGI(TAG, "Tuya ESP32 Example started successfully");
    ESP_LOGI(TAG, "Device name: %s", device_state.device_name);
    ESP_LOGI(TAG, "UART: %d baud, TX: GPIO%d, RX: GPIO%d", UART_BAUD_RATE, UART_TX_PIN, UART_RX_PIN);
    
    // Main loop - demonstrate local control
    uint32_t counter = 0;
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(5000));
        
        // Toggle LED every 10 seconds for demonstration
        if (++counter % 2 == 0) {
            tuya_command_msg_t cmd = {
                .type = CMD_LED_TOGGLE
            };
            xQueueSend(tuya_command_queue, &cmd, 0);
        }
        
        ESP_LOGI(TAG, "System running - LED: %s, Brightness: %d", 
                 device_state.led_state ? "ON" : "OFF", device_state.brightness);
    }
}


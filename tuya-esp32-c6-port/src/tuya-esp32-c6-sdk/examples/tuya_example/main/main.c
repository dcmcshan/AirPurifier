/*
 * Tuya ESP32-C6 Example Application
 * 
 * This example demonstrates the usage of the Tuya MCU driver for ESP32-C6.
 */

#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "driver/gpio.h"

#include "tuya_mcu_driver.h"

static const char *TAG = "TUYA_EXAMPLE";

// GPIO configuration for ESP32-C6
#define LED_GPIO        GPIO_NUM_8   // Onboard LED
#define BUTTON_GPIO     GPIO_NUM_9   // Boot button
#define UART_TX_PIN     GPIO_NUM_21  // UART0 TX
#define UART_RX_PIN     GPIO_NUM_20  // UART0 RX

// Tuya MCU configuration
static tuya_config_t tuya_config = {
    .uart_num = UART_NUM_0,
    .uart_tx_pin = UART_TX_PIN,
    .uart_rx_pin = UART_RX_PIN,
    .uart_baud_rate = 9600,
    .led_pin = LED_GPIO,
    .button_pin = BUTTON_GPIO,
    .low_power_mode = false,
    .heartbeat_interval = 10000,
    .timeout_ms = 1000
};

/**
 * @brief GPIO initialization
 */
static void gpio_init(void)
{
    // Configure LED GPIO
    gpio_config_t led_config = {
        .pin_bit_mask = (1ULL << LED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&led_config);

    // Set initial LED state
    gpio_set_level(LED_GPIO, 0);
}

/**
 * @brief Data point callback function
 */
static void tuya_dp_callback(uint8_t dp_id, uint8_t dp_type, const uint8_t *value, size_t len)
{
    ESP_LOGI(TAG, "DP Callback: id=%u, type=%u, len=%zu", dp_id, dp_type, len);
}

/**
 * @brief State change callback function
 */
static void tuya_state_callback(tuya_state_t state)
{
    ESP_LOGI(TAG, "Tuya State: %u", state);
}

/**
 * @brief WiFi state callback function
 */
static void tuya_wifi_callback(bool connected)
{
    ESP_LOGI(TAG, "Tuya WiFi: %s", connected ? "Connected" : "Disconnected");
}

/**
 * @brief Main task for periodic operations
 */
static void main_task(void *pvParameters)
{
    uint32_t counter = 0;

    while (1) {
        // Send periodic updates every 5 seconds
        if (counter % 5 == 0) {
            // Send test data points
            tuya_mcu_send_bool(1, (counter / 5) % 2);  // Toggle power
            tuya_mcu_send_value(3, counter % 100);      // Brightness
            tuya_mcu_send_string(4, "FFFFFF");          // White color

            // Print statistics
            ESP_LOGI(TAG, "Stats - Packets: %" PRIu32 ", Errors: %" PRIu32 ", State: %u", 
                     tuya_mcu_get_packet_count(), 
                     tuya_mcu_get_error_count(),
                     tuya_mcu_get_state());
        }

        counter++;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/**
 * @brief Main function
 */
void app_main(void)
{
    ESP_LOGI(TAG, "Tuya ESP32-C6 Example Starting...");

    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Initialize GPIO
    gpio_init();

    // Initialize Tuya MCU driver
    ret = tuya_mcu_init(&tuya_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize Tuya MCU driver: %s", esp_err_to_name(ret));
        return;
    }

    // Set callbacks
    tuya_mcu_set_dp_callback(tuya_dp_callback);
    tuya_mcu_set_state_callback(tuya_state_callback);
    tuya_mcu_set_wifi_callback(tuya_wifi_callback);

    // Start Tuya MCU communication
    ret = tuya_mcu_start();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start Tuya MCU communication: %s", esp_err_to_name(ret));
        return;
    }

    // Create main task
    xTaskCreate(main_task, "main_task", 4096, NULL, 5, NULL);

    ESP_LOGI(TAG, "Tuya ESP32-C6 Example Started Successfully");
    ESP_LOGI(TAG, "Check serial output for Tuya MCU communication logs");
}

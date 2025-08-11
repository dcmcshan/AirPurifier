/*
 * Tuya ESP32-C6 Example Application
 * 
 * This example demonstrates the usage of the Tuya MCU driver for ESP32-C6.
 * It shows how to initialize the driver, handle data points, and manage
 * the communication with Tuya MCU devices.
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "driver/gpio.h"
#include "esp_timer.h"

#include "tuya_mcu_driver.h"

static const char *TAG = "TUYA_EXAMPLE";

// WiFi configuration
#define WIFI_SSID "your_wifi_ssid"
#define WIFI_PASS "your_wifi_password"

// GPIO configuration for ESP32-C6
#define LED_GPIO        GPIO_NUM_8   // Onboard LED
#define BUTTON_GPIO     GPIO_NUM_9   // Boot button
#define UART_TX_PIN     GPIO_NUM_21  // UART0 TX
#define UART_RX_PIN     GPIO_NUM_20  // UART0 RX

// Event group bits
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

// Event group handle
static EventGroupHandle_t s_wifi_event_group;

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

// Data point IDs (example values - adjust based on your Tuya device)
#define DP_POWER        1   // Boolean - Power on/off
#define DP_MODE         2   // Enum - Mode selection
#define DP_BRIGHTNESS   3   // Value - Brightness level
#define DP_COLOR        4   // String - Color information
#define DP_TEMPERATURE  5   // Value - Temperature sensor
#define DP_HUMIDITY     6   // Value - Humidity sensor

// Global variables
static bool power_state = false;
static uint8_t current_mode = 0;
static uint32_t brightness = 50;
static char color_string[8] = "FFFFFF";
static int16_t temperature = 250; // 25.0°C * 10
static uint8_t humidity = 60;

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

    // Configure button GPIO
    gpio_config_t button_config = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE,
    };
    gpio_config(&button_config);

    // Set initial LED state
    gpio_set_level(LED_GPIO, 0);
}

/**
 * @brief WiFi event handler
 */
static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                              int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI(TAG, "WiFi connection failed");
        xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
        esp_wifi_connect();
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Got IP:" IPSTR, IP2STR(&event->ip_info.ip));
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

/**
 * @brief Initialize WiFi
 */
static void wifi_init(void)
{
    s_wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        &instance_got_ip));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {
                .capable = true,
                .required = false
            },
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "wifi_init finished.");

    // Wait for WiFi connection
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
            WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
            pdFALSE,
            pdFALSE,
            portMAX_DELAY);

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "Connected to WiFi");
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGI(TAG, "Failed to connect to WiFi");
    } else {
        ESP_LOGE(TAG, "Unexpected event");
    }
}

/**
 * @brief Data point callback function
 */
static void tuya_dp_callback(uint8_t dp_id, uint8_t dp_type, const uint8_t *value, size_t len)
{
    ESP_LOGI(TAG, "DP Callback: id=%d, type=%d, len=%d", dp_id, dp_type, len);

    switch (dp_id) {
        case DP_POWER:
            if (dp_type == DP_TYPE_BOOL && len >= 1) {
                power_state = (value[0] != 0);
                gpio_set_level(LED_GPIO, power_state ? 1 : 0);
                ESP_LOGI(TAG, "Power: %s", power_state ? "ON" : "OFF");
            }
            break;

        case DP_MODE:
            if (dp_type == DP_TYPE_ENUM && len >= 4) {
                current_mode = (value[0] << 24) | (value[1] << 16) | (value[2] << 8) | value[3];
                ESP_LOGI(TAG, "Mode: %d", current_mode);
            }
            break;

        case DP_BRIGHTNESS:
            if (dp_type == DP_TYPE_VALUE && len >= 4) {
                brightness = (value[0] << 24) | (value[1] << 16) | (value[2] << 8) | value[3];
                ESP_LOGI(TAG, "Brightness: %d", brightness);
            }
            break;

        case DP_COLOR:
            if (dp_type == DP_TYPE_STRING && len > 0) {
                size_t copy_len = (len < sizeof(color_string) - 1) ? len : sizeof(color_string) - 1;
                memcpy(color_string, value, copy_len);
                color_string[copy_len] = '\0';
                ESP_LOGI(TAG, "Color: %s", color_string);
            }
            break;

        case DP_TEMPERATURE:
            if (dp_type == DP_TYPE_VALUE && len >= 4) {
                temperature = (value[0] << 24) | (value[1] << 16) | (value[2] << 8) | value[3];
                ESP_LOGI(TAG, "Temperature: %.1f°C", temperature / 10.0f);
            }
            break;

        case DP_HUMIDITY:
            if (dp_type == DP_TYPE_VALUE && len >= 4) {
                humidity = (value[0] << 24) | (value[1] << 16) | (value[2] << 8) | value[3];
                ESP_LOGI(TAG, "Humidity: %d%%", humidity);
            }
            break;

        default:
            ESP_LOGW(TAG, "Unknown DP ID: %d", dp_id);
            break;
    }
}

/**
 * @brief State change callback function
 */
static void tuya_state_callback(tuya_state_t state)
{
    const char *state_names[] = {
        "INIT", "WAIT_ACK_INIT", "PRODUCT", "WAIT_ACK_PRODUCT",
        "WAIT_OPTIONAL_NEW_FEATURES", "CONF", "WAIT_ACK_CONF",
        "WIFI_STATE", "WAIT_ACK_WIFI", "QUERY_STATE", "WAIT_ACK_QUERY",
        "SEND_CMD", "WAIT_ACK_CMD", "SEND_HEARTBEAT", "WAIT_ACK_HEARTBEAT",
        "RUNNING"
    };

    ESP_LOGI(TAG, "Tuya State: %s", state_names[state]);
}

/**
 * @brief WiFi state callback function
 */
static void tuya_wifi_callback(bool connected)
{
    ESP_LOGI(TAG, "Tuya WiFi: %s", connected ? "Connected" : "Disconnected");
}

/**
 * @brief Button interrupt handler
 */
static void IRAM_ATTR button_isr_handler(void* arg)
{
    // Toggle power state
    power_state = !power_state;
    gpio_set_level(LED_GPIO, power_state ? 1 : 0);
    
    // Send power state to Tuya MCU
    tuya_mcu_send_bool(DP_POWER, power_state);
    
    ESP_LOGI(TAG, "Button pressed - Power: %s", power_state ? "ON" : "OFF");
}

/**
 * @brief Initialize button interrupt
 */
static void button_interrupt_init(void)
{
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_GPIO, button_isr_handler, NULL);
}

/**
 * @brief Main task for periodic operations
 */
static void main_task(void *pvParameters)
{
    uint32_t last_time = esp_timer_get_time() / 1000;
    uint32_t counter = 0;

    while (1) {
        uint32_t current_time = esp_timer_get_time() / 1000;

        // Send periodic updates every 5 seconds
        if (current_time - last_time >= 5000) {
            counter++;

            // Simulate sensor readings
            temperature = 250 + (counter % 20) - 10; // 20-30°C
            humidity = 50 + (counter % 20); // 50-70%

            // Send sensor data to Tuya MCU
            tuya_mcu_send_value(DP_TEMPERATURE, temperature);
            tuya_mcu_send_value(DP_HUMIDITY, humidity);

            // Send current state
            tuya_mcu_send_bool(DP_POWER, power_state);
            tuya_mcu_send_enum(DP_MODE, current_mode);
            tuya_mcu_send_value(DP_BRIGHTNESS, brightness);
            tuya_mcu_send_string(DP_COLOR, color_string);

            // Print statistics
            ESP_LOGI(TAG, "Stats - Packets: %d, Errors: %d, State: %d", 
                     tuya_mcu_get_packet_count(), 
                     tuya_mcu_get_error_count(),
                     tuya_mcu_get_state());

            last_time = current_time;
        }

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

    // Initialize WiFi
    wifi_init();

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

    // Initialize button interrupt
    button_interrupt_init();

    // Create main task
    xTaskCreate(main_task, "main_task", 4096, NULL, 5, NULL);

    ESP_LOGI(TAG, "Tuya ESP32-C6 Example Started Successfully");
    ESP_LOGI(TAG, "Press the button to toggle power state");
    ESP_LOGI(TAG, "Check serial output for Tuya MCU communication logs");
}


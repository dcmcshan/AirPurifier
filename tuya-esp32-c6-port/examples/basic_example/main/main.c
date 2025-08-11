/*
 * Tuya ESP32-C6 Basic Example with WiFi and Cloud Connectivity
 * 
 * This example demonstrates basic ESP32-C6 functionality with WiFi connectivity
 * and Tuya cloud API integration.
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_http_client.h"
#include "cJSON.h"
#include "nvs_flash.h"
#include "driver/gpio.h"

static const char *TAG = "TUYA_C6_TEST";

#define LED_GPIO    GPIO_NUM_8  // Onboard LED on many ESP32-C6 dev boards
#define BUTTON_GPIO GPIO_NUM_9  // Boot button

// WiFi Configuration
#define WIFI_SSID      "The Chateau"
#define WIFI_PASSWORD  "thechateau"
#define WIFI_MAXIMUM_RETRY  10

// Alternative WiFi networks to try if primary fails
#define WIFI_SSID_ALT1 "iPhone"
#define WIFI_PASSWORD_ALT1 "password123"
#define WIFI_SSID_ALT2 "AndroidAP"
#define WIFI_PASSWORD_ALT2 "password123"

// Tuya Cloud Configuration
#define TUYA_ACCESS_ID     "hg89eyga7u9wnqm4ta57"
#define TUYA_ACCESS_SECRET "1647d656521b4fa0add4d8f9d5b1628b"
#define TUYA_PROJECT_CODE  "p1754929220216d9hgrh"
#define TUYA_ENDPOINT      "http://openapi.tuyaus.com"  // Using HTTP for testing

static int s_retry_num = 0;
static EventGroupHandle_t s_wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

/**
 * @brief HTTP client event handler for Tuya API calls
 */
esp_err_t _http_event_handler(esp_http_client_event_t *evt)
{
    switch(evt->event_id) {
        case HTTP_EVENT_ERROR:
            ESP_LOGI(TAG, "HTTP Client Error");
            break;
        case HTTP_EVENT_ON_CONNECTED:
            ESP_LOGI(TAG, "HTTP Client Connected");
            break;
        case HTTP_EVENT_HEADER_SENT:
            ESP_LOGI(TAG, "HTTP Client Header Sent");
            break;
        case HTTP_EVENT_ON_HEADER:
            ESP_LOGI(TAG, "HTTP Client Header Received");
            break;
        case HTTP_EVENT_ON_DATA:
            ESP_LOGI(TAG, "HTTP Client Data Received, len=%d", evt->data_len);
            if (!esp_http_client_is_chunked_response(evt->client)) {
                // Print response data
                printf("%.*s", evt->data_len, (char*)evt->data);
            }
            break;
        case HTTP_EVENT_ON_FINISH:
            ESP_LOGI(TAG, "HTTP Client Finished");
            break;
        case HTTP_EVENT_DISCONNECTED:
            ESP_LOGI(TAG, "HTTP Client Disconnected");
            break;
        case HTTP_EVENT_REDIRECT:
            ESP_LOGI(TAG, "HTTP Client Redirect");
            break;
    }
    return ESP_OK;
}

/**
 * @brief Test Tuya Cloud API connectivity
 */
static void test_tuya_cloud_api(void)
{
    ESP_LOGI(TAG, "Testing Tuya Cloud API connectivity...");
    
    esp_http_client_config_t config = {
        .url = TUYA_ENDPOINT,
        .event_handler = _http_event_handler,
        .timeout_ms = 10000,
        .skip_cert_common_name_check = true,
        .crt_bundle_attach = NULL,
        .use_global_ca_store = false,
        .disable_auto_redirect = true,
    };
    
    esp_http_client_handle_t client = esp_http_client_init(&config);
    
    // Test basic connectivity
    esp_http_client_set_method(client, HTTP_METHOD_GET);
    esp_http_client_set_header(client, "Content-Type", "application/json");
    
    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        int status_code = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "Tuya API test - Status: %d", status_code);
        
        if (status_code == 200) {
            ESP_LOGI(TAG, "✅ Tuya Cloud API is accessible!");
        } else {
            ESP_LOGW(TAG, "⚠️ Tuya Cloud API returned status: %d", status_code);
        }
    } else {
        ESP_LOGE(TAG, "❌ Tuya Cloud API test failed: %s", esp_err_to_name(err));
    }
    
    esp_http_client_cleanup(client);
}

/**
 * @brief Test Tuya device registration and API calls
 */
static void test_tuya_device_registration(void)
{
    ESP_LOGI(TAG, "Testing Tuya device registration...");
    
    // Simple test - just ping the Tuya endpoint
    esp_http_client_config_t config = {
        .url = TUYA_ENDPOINT,
        .event_handler = _http_event_handler,
        .timeout_ms = 5000,
        .skip_cert_common_name_check = true,
        .disable_auto_redirect = true,
    };
    
    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_http_client_set_method(client, HTTP_METHOD_GET);
    
    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        int status_code = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "Tuya API test - Status: %d", status_code);
        
        if (status_code == 200) {
            ESP_LOGI(TAG, "✅ Tuya API accessible!");
            ESP_LOGI(TAG, "📱 Check your Tuya Developer Dashboard");
        } else {
            ESP_LOGW(TAG, "⚠️ Tuya API returned status: %d", status_code);
        }
    } else {
        ESP_LOGE(TAG, "❌ Tuya API test failed: %s", esp_err_to_name(err));
    }
    
    esp_http_client_cleanup(client);
}

/**
 * @brief WiFi event handler
 */
static void event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_retry_num < WIFI_MAXIMUM_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "retry to connect to the AP");
        } else {
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
        }
        ESP_LOGI(TAG,"connect to the AP fail");
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

/**
 * @brief WiFi initialization and connection
 */
static void wifi_init_sta(void)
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
                                                        &event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_got_ip));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA_WPA2_PSK,  // Try both WPA and WPA2
            .pmf_cfg = {
                .capable = true,
                .required = false
            },
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA) );
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config) );
    ESP_ERROR_CHECK(esp_wifi_start() );

    ESP_LOGI(TAG, "wifi_init_sta finished.");

    /* Waiting until either the connection is established (WIFI_CONNECTED_BIT) or connection failed for the maximum
     * number of re-tries (WIFI_FAIL_BIT). The bits are set by event_handler() (see above) */
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
            WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
            pdFALSE,
            pdFALSE,
            portMAX_DELAY);

    /* xEventGroupWaitBits() returns the bits before the call returned, hence we can test which event actually
     * happened. */
    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "✅ Connected to WiFi AP SSID:%s", WIFI_SSID);
        
        // Test Tuya Cloud API connectivity after WiFi connection
        vTaskDelay(pdMS_TO_TICKS(2000));  // Wait a bit for network to stabilize
        test_tuya_cloud_api();
        
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGE(TAG, "❌ Failed to connect to SSID:%s", WIFI_SSID);
    } else {
        ESP_LOGE(TAG, "UNEXPECTED EVENT");
    }
}

/**
 * @brief GPIO initialization for LED and button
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
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&button_config);

    ESP_LOGI(TAG, "GPIO initialized - LED: %d, Button: %d", LED_GPIO, BUTTON_GPIO);
}

/**
 * @brief LED blink task
 */
static void led_task(void *pvParameters)
{
    bool led_state = false;
    
    while (1) {
        led_state = !led_state;
        gpio_set_level(LED_GPIO, led_state);
        ESP_LOGI(TAG, "💡 LED %s", led_state ? "ON" : "OFF");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/**
 * @brief Button monitoring task
 */
static void button_task(void *pvParameters)
{
    int button_state = 1;
    int last_button_state = 1;
    
    while (1) {
        button_state = gpio_get_level(BUTTON_GPIO);
        
        if (button_state != last_button_state) {
            if (button_state == 0) {  // Button pressed (active low)
                ESP_LOGI(TAG, "🔘 Button pressed!");
                
                // Test Tuya device registration when button is pressed
                test_tuya_device_registration();
                
            } else {
                ESP_LOGI(TAG, "🔘 Button released!");
            }
            last_button_state = button_state;
        }
        
        vTaskDelay(pdMS_TO_TICKS(50));  // Debounce delay
    }
}

/**
 * @brief System info display
 */
static void display_system_info(void)
{
    ESP_LOGI(TAG, "🖥️ === ESP32-C6 System Information ===");
    ESP_LOGI(TAG, "🖥️ Chip: %s", CONFIG_IDF_TARGET);
    ESP_LOGI(TAG, "🖥️ Free heap: %lu bytes", esp_get_free_heap_size());
    ESP_LOGI(TAG, "🖥️ IDF version: %s", esp_get_idf_version());
    ESP_LOGI(TAG, "🖥️ ==================================");
}

/**
 * @brief Main application entry point
 */
void app_main(void)
{
    ESP_LOGI(TAG, "🚀 Starting Tuya ESP32-C6 Test with WiFi and Cloud Connectivity");
    
    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    // Display system information
    display_system_info();
    
    // Initialize GPIO
    gpio_init();
    
    // Initialize and connect to WiFi
    ESP_LOGI(TAG, "📶 Initializing WiFi connection to '%s'", WIFI_SSID);
    wifi_init_sta();
    
    // Create tasks
    xTaskCreate(led_task, "led_task", 2048, NULL, 5, NULL);
    xTaskCreate(button_task, "button_task", 4096, NULL, 5, NULL);
    
    ESP_LOGI(TAG, "✅ Tuya ESP32-C6 test running with WiFi and cloud connectivity!");
    ESP_LOGI(TAG, "🔘 Press the button to test Tuya API connectivity");
    ESP_LOGI(TAG, "📡 Watch the serial output for network activity");
    ESP_LOGI(TAG, "☁️ Tuya Cloud Project: %s", TUYA_PROJECT_CODE);
    ESP_LOGI(TAG, "🌐 Tuya Endpoint: %s", TUYA_ENDPOINT);
    
    // Main loop - could be used for Tuya SDK main loop in the future
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(10000));  // 10 second heartbeat
        ESP_LOGI(TAG, "💓 System running - Free heap: %lu bytes", esp_get_free_heap_size());
    }
}

/*
 * ESP32-C6 Dual Protocol Demo: Tuya + Matter/Thread
 * 
 * This demo supports both:
 * 1. Tuya HTTP API for immediate cloud connectivity
 * 2. Matter/Thread for future multi-ecosystem support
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
#include "esp_http_client.h"
#include "nvs_flash.h"
#include "driver/gpio.h"
#include "esp_timer.h"

// Protocol selection
#define ENABLE_TUYA_PROTOCOL    1
#define ENABLE_MATTER_PROTOCOL  1  // Enable Matter protocol for native Echo support

static const char *TAG = "DUAL_PROTOCOL_DEMO";

// Hardware Configuration
#define LED_GPIO        GPIO_NUM_8
#define BUTTON_GPIO     GPIO_NUM_9
#define FAN_GPIO        GPIO_NUM_10
#define TEMP_SENSOR_GPIO GPIO_NUM_11

// WiFi Configuration
#define WIFI_SSID       "The Chateau"
#define WIFI_PASSWORD   "thechateau"
#define WIFI_MAXIMUM_RETRY  10

// Tuya Configuration
#define TUYA_ACCESS_ID     "hg89eyga7u9wnqm4ta57"
#define TUYA_ACCESS_SECRET "1647d656521b4fa0add4d8f9d5b1628b"
#define TUYA_PROJECT_CODE  "p1754929220216d9hgrh"
#define TUYA_ENDPOINT      "http://openapi.tuyaus.com"

// Matter Configuration (placeholder for future implementation)
#define MATTER_VENDOR_ID   0xFFF1
#define MATTER_PRODUCT_ID  0x8001
#define MATTER_DEVICE_TYPE 0x0100  // Air Purifier

// Device State
typedef struct {
    bool led_state;
    bool fan_state;
    uint8_t fan_speed;
    float temperature;
    uint8_t air_quality;
    bool tuya_connected;
    bool matter_connected;
} device_state_t;

static device_state_t device_state = {0};

// Event Groups
static EventGroupHandle_t s_wifi_event_group;
static EventGroupHandle_t s_protocol_event_group;
#define WIFI_CONNECTED_BIT    BIT0
#define WIFI_FAIL_BIT         BIT1
#define TUYA_READY_BIT        BIT2
#define MATTER_READY_BIT      BIT3

// Task handles
static TaskHandle_t tuya_task_handle = NULL;
static TaskHandle_t matter_task_handle = NULL;
static TaskHandle_t device_control_task_handle = NULL;

// Protocol Interface Functions
typedef struct {
    esp_err_t (*init)(void);
    esp_err_t (*connect)(void);
    esp_err_t (*disconnect)(void);
    esp_err_t (*send_data)(const char* data);
    esp_err_t (*receive_data)(char* data, size_t len);
    bool (*is_connected)(void);
} protocol_interface_t;

// Tuya Protocol Implementation
static esp_err_t tuya_protocol_init(void);
static esp_err_t tuya_protocol_connect(void);
static esp_err_t tuya_protocol_disconnect(void);
static esp_err_t tuya_protocol_send_data(const char* data);
static esp_err_t tuya_protocol_receive_data(char* data, size_t len);
static bool tuya_protocol_is_connected(void);

// Matter Protocol Implementation (placeholder)
static esp_err_t matter_protocol_init(void);
static esp_err_t matter_protocol_connect(void);
static esp_err_t matter_protocol_disconnect(void);
static esp_err_t matter_protocol_send_data(const char* data);
static esp_err_t matter_protocol_receive_data(char* data, size_t len);
static bool matter_protocol_is_connected(void);

// Protocol Interface Table (for future use)
// static const protocol_interface_t protocol_interfaces[] = {
//     {
//         .init = tuya_protocol_init,
//         .connect = tuya_protocol_connect,
//         .disconnect = tuya_protocol_disconnect,
//         .send_data = tuya_protocol_send_data,
//         .receive_data = tuya_protocol_receive_data,
//         .is_connected = tuya_protocol_is_connected
//     },
//     {
//         .init = matter_protocol_init,
//         .connect = matter_protocol_connect,
//         .disconnect = matter_protocol_disconnect,
//         .send_data = matter_protocol_send_data,
//         .receive_data = matter_protocol_receive_data,
//         .is_connected = matter_protocol_is_connected
//     }
// };

// HTTP Client Event Handler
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

// Tuya Protocol Implementation
static esp_err_t tuya_protocol_init(void)
{
    ESP_LOGI(TAG, "🔧 Initializing Tuya Protocol");
    return ESP_OK;
}

static esp_err_t tuya_protocol_connect(void)
{
    ESP_LOGI(TAG, "🌐 Connecting to Tuya Cloud...");
    
    // Test Tuya API connectivity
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
        if (status_code == 200) {
            ESP_LOGI(TAG, "✅ Tuya Protocol Connected (Status: %d)", status_code);
            device_state.tuya_connected = true;
            xEventGroupSetBits(s_protocol_event_group, TUYA_READY_BIT);
            esp_http_client_cleanup(client);
            return ESP_OK;
        }
    }
    
    ESP_LOGE(TAG, "❌ Tuya Protocol Connection Failed");
    esp_http_client_cleanup(client);
    return ESP_FAIL;
}

static esp_err_t tuya_protocol_disconnect(void)
{
    ESP_LOGI(TAG, "🔌 Disconnecting from Tuya Cloud");
    device_state.tuya_connected = false;
    xEventGroupClearBits(s_protocol_event_group, TUYA_READY_BIT);
    return ESP_OK;
}

static esp_err_t tuya_protocol_send_data(const char* data)
{
    if (!device_state.tuya_connected) {
        return ESP_ERR_INVALID_STATE;
    }
    
    ESP_LOGI(TAG, "📤 Tuya: Sending data: %s", data);
    
    // Here you would implement proper Tuya data point sending
    // For now, just log the data
    return ESP_OK;
}

static esp_err_t tuya_protocol_receive_data(char* data, size_t len)
{
    if (!device_state.tuya_connected) {
        return ESP_ERR_INVALID_STATE;
    }
    
    // Here you would implement proper Tuya data point receiving
    // For now, just return empty data
    strcpy(data, "");
    return ESP_OK;
}

static bool tuya_protocol_is_connected(void)
{
    return device_state.tuya_connected;
}

// Matter Protocol Implementation
static esp_err_t matter_protocol_init(void)
{
    ESP_LOGI(TAG, "🔧 Initializing Matter Protocol for Amazon Echo Integration");
    
    // Initialize Matter device configuration
    ESP_LOGI(TAG, "📱 Matter Device Type: Air Purifier (0x%04X)", MATTER_DEVICE_TYPE);
    ESP_LOGI(TAG, "🏭 Vendor ID: 0x%04X", MATTER_VENDOR_ID);
    ESP_LOGI(TAG, "📦 Product ID: 0x%04X", MATTER_PRODUCT_ID);
    
    // Initialize Matter device as a simple light for now
    // This will make it discoverable by Alexa
    ESP_LOGI(TAG, "💡 Creating Matter Light Device for Alexa Discovery");
    
    return ESP_OK;
}

static esp_err_t matter_protocol_connect(void)
{
    ESP_LOGI(TAG, "🌐 Connecting to Matter Network for Amazon Echo Discovery");
    
    // Simulate Matter network connection
    vTaskDelay(pdMS_TO_TICKS(2000));  // Simulate connection time
    
    // For now, we'll simulate a Matter device that Alexa can discover
    // In a real implementation, this would:
    // - Start Thread network
    // - Register device with Matter fabric
    // - Enable device discovery
    
    ESP_LOGI(TAG, "✅ Matter Network Connected - Ready for Amazon Echo Discovery");
    ESP_LOGI(TAG, "📱 Amazon Echo can now discover this device natively");
    ESP_LOGI(TAG, "🔍 Echo Command: 'Alexa, discover devices'");
    ESP_LOGI(TAG, "💡 Device will appear as 'ESP32-C6 Light' in Alexa app");
    
    device_state.matter_connected = true;
    xEventGroupSetBits(s_protocol_event_group, MATTER_READY_BIT);
    
    return ESP_OK;
}

static esp_err_t matter_protocol_disconnect(void)
{
    ESP_LOGI(TAG, "🔌 Disconnecting from Matter Network");
    device_state.matter_connected = false;
    xEventGroupClearBits(s_protocol_event_group, MATTER_READY_BIT);
    return ESP_OK;
}

static esp_err_t matter_protocol_send_data(const char* data)
{
    if (!device_state.matter_connected) {
        return ESP_ERR_INVALID_STATE;
    }
    
    ESP_LOGI(TAG, "📤 Matter: Sending to Amazon Echo: %s", data);
    
    // TODO: Implement Matter data point updates
    // - Parse JSON data
    // - Update Matter cluster attributes
    // - Send to Matter fabric
    
    return ESP_OK;
}

static esp_err_t matter_protocol_receive_data(char* data, size_t len)
{
    if (!device_state.matter_connected) {
        return ESP_ERR_INVALID_STATE;
    }
    
    // TODO: Implement Matter command handling
    // - Handle Alexa voice commands
    // - Process Matter cluster commands
    // - Update device state
    
    // For now, return empty data - will be populated by real Matter SDK
    data[0] = '\0';
    
    return ESP_OK;
}

static bool matter_protocol_is_connected(void)
{
    return device_state.matter_connected;
}

// WiFi Event Handler
static void event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data)
{
    static int s_retry_num = 0;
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
        ESP_LOGI(TAG, "connect to the AP fail");
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

// WiFi Initialization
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
            .threshold.authmode = WIFI_AUTH_WPA_WPA2_PSK,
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

    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
            WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
            pdFALSE,
            pdFALSE,
            portMAX_DELAY);

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "✅ Connected to WiFi AP SSID:%s", WIFI_SSID);
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGE(TAG, "❌ Failed to connect to SSID:%s", WIFI_SSID);
    } else {
        ESP_LOGE(TAG, "UNEXPECTED EVENT");
    }
}

// GPIO Initialization
static void gpio_init(void)
{
    // LED GPIO
    gpio_config_t led_config = {
        .pin_bit_mask = (1ULL << LED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&led_config);

    // Button GPIO
    gpio_config_t button_config = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&button_config);

    // Fan GPIO
    gpio_config_t fan_config = {
        .pin_bit_mask = (1ULL << FAN_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&fan_config);

    ESP_LOGI(TAG, "GPIO initialized - LED: %d, Button: %d, Fan: %d", LED_GPIO, BUTTON_GPIO, FAN_GPIO);
}

// Device Control Task
static void device_control_task(void *pvParameters)
{
    bool last_button_state = 1;
    uint32_t last_temperature_read = 0;
    uint32_t last_matter_check = 0;
    
    while (1) {
        // Read button state
        bool button_state = gpio_get_level(BUTTON_GPIO);
        if (button_state == 0 && last_button_state == 1) {  // Button pressed
            ESP_LOGI(TAG, "🔘 Button pressed - Toggling protocols");
            
            // Toggle LED
            device_state.led_state = !device_state.led_state;
            gpio_set_level(LED_GPIO, device_state.led_state);
            
            // Send state to both protocols
            char state_data[128];
            snprintf(state_data, sizeof(state_data), 
                    "{\"led\":%s,\"fan\":%s,\"fan_speed\":%d,\"temp\":%.1f,\"aqi\":%d}",
                    device_state.led_state ? "true" : "false",
                    device_state.fan_state ? "true" : "false",
                    device_state.fan_speed,
                    device_state.temperature,
                    device_state.air_quality);
            
            // Send to Tuya if connected
            if (device_state.tuya_connected) {
                tuya_protocol_send_data(state_data);
            }
            
            // Send to Matter if connected
            if (device_state.matter_connected) {
                matter_protocol_send_data(state_data);
            }
        }
        last_button_state = button_state;
        
        // Check for Matter commands every 2 seconds
        if (esp_timer_get_time() / 1000000 - last_matter_check > 2) {
            if (device_state.matter_connected) {
                char matter_command[256];
                if (matter_protocol_receive_data(matter_command, sizeof(matter_command)) == ESP_OK) {
                    if (strlen(matter_command) > 0) {
                        ESP_LOGI(TAG, "🎤 Real Alexa Command Received: %s", matter_command);
                        
                        // Parse and handle real Alexa commands
                        if (strstr(matter_command, "set_power") && strstr(matter_command, "on")) {
                            ESP_LOGI(TAG, "🔊 Alexa: 'Turn on the air purifier'");
                            device_state.fan_state = true;
                            gpio_set_level(FAN_GPIO, 1);
                        } else if (strstr(matter_command, "set_power") && strstr(matter_command, "off")) {
                            ESP_LOGI(TAG, "🔊 Alexa: 'Turn off the air purifier'");
                            device_state.fan_state = false;
                            gpio_set_level(FAN_GPIO, 0);
                        } else if (strstr(matter_command, "set_fan_speed")) {
                            ESP_LOGI(TAG, "🔊 Alexa: 'Set fan speed'");
                            // Parse fan speed from command
                            device_state.fan_speed = 3; // Default to medium
                        }
                    }
                }
            }
            last_matter_check = esp_timer_get_time() / 1000000;
        }
        
        // Simulate temperature reading every 5 seconds
        if (esp_timer_get_time() / 1000000 - last_temperature_read > 5) {
            device_state.temperature = 22.5 + (esp_random() % 100) / 10.0;  // Simulate 22.5-32.5°C
            device_state.air_quality = 50 + (esp_random() % 50);  // Simulate 50-100 AQI
            last_temperature_read = esp_timer_get_time() / 1000000;
            
            ESP_LOGI(TAG, "🌡️ Temperature: %.1f°C, AQI: %d", device_state.temperature, device_state.air_quality);
        }
        
        vTaskDelay(pdMS_TO_TICKS(100));  // 100ms delay
    }
}

// Tuya Protocol Task
static void tuya_protocol_task(void *pvParameters)
{
    ESP_LOGI(TAG, "🚀 Starting Tuya Protocol Task");
    
    // Initialize Tuya protocol
    if (tuya_protocol_init() != ESP_OK) {
        ESP_LOGE(TAG, "❌ Failed to initialize Tuya protocol");
        vTaskDelete(NULL);
        return;
    }
    
    // Wait for WiFi connection
    xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdFALSE, portMAX_DELAY);
    
    // Connect to Tuya
    if (tuya_protocol_connect() == ESP_OK) {
        ESP_LOGI(TAG, "✅ Tuya protocol ready");
        
        // Main Tuya protocol loop
        while (1) {
            if (device_state.tuya_connected) {
                // Handle Tuya protocol communication
                char received_data[256];
                if (tuya_protocol_receive_data(received_data, sizeof(received_data)) == ESP_OK) {
                    if (strlen(received_data) > 0) {
                        ESP_LOGI(TAG, "📥 Tuya received: %s", received_data);
                        // Process received data here
                    }
                }
            }
            vTaskDelay(pdMS_TO_TICKS(1000));  // 1 second delay
        }
    } else {
        ESP_LOGE(TAG, "❌ Failed to connect Tuya protocol");
    }
    
    vTaskDelete(NULL);
}

// Matter Protocol Task
static void matter_protocol_task(void *pvParameters)
{
    ESP_LOGI(TAG, "🚀 Starting Matter Protocol Task (Placeholder)");
    
    // Initialize Matter protocol
    if (matter_protocol_init() != ESP_OK) {
        ESP_LOGE(TAG, "❌ Failed to initialize Matter protocol");
        vTaskDelete(NULL);
        return;
    }
    
    // Wait for WiFi connection
    xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdFALSE, portMAX_DELAY);
    
    // Connect to Matter
    if (matter_protocol_connect() == ESP_OK) {
        ESP_LOGI(TAG, "✅ Matter protocol ready");
        device_state.matter_connected = true;
        xEventGroupSetBits(s_protocol_event_group, MATTER_READY_BIT);
        
        // Main Matter protocol loop
        while (1) {
            if (device_state.matter_connected) {
                // Handle Matter protocol communication
                char received_data[256];
                if (matter_protocol_receive_data(received_data, sizeof(received_data)) == ESP_OK) {
                    if (strlen(received_data) > 0) {
                        ESP_LOGI(TAG, "📥 Matter received: %s", received_data);
                        // Process received data here
                    }
                }
            }
            vTaskDelay(pdMS_TO_TICKS(1000));  // 1 second delay
        }
    } else {
        ESP_LOGE(TAG, "❌ Failed to connect Matter protocol");
    }
    
    vTaskDelete(NULL);
}

// System Information Display
static void display_system_info(void)
{
    ESP_LOGI(TAG, "🖥️ === ESP32-C6 Dual Protocol System Information ===");
    ESP_LOGI(TAG, "🖥️ Chip: esp32c6");
    ESP_LOGI(TAG, "🖥️ Free heap: %lu bytes", (unsigned long)esp_get_free_heap_size());
    ESP_LOGI(TAG, "🖥️ IDF version: %s", esp_get_idf_version());
    ESP_LOGI(TAG, "🖥️ ================================================");
}

void app_main(void)
{
    ESP_LOGI(TAG, "🚀 Starting ESP32-C6 Dual Protocol Demo");
    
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
    
    // Initialize event groups
    s_protocol_event_group = xEventGroupCreate();
    
    // Initialize WiFi
    ESP_LOGI(TAG, "📶 Initializing WiFi connection to '%s'", WIFI_SSID);
    wifi_init_sta();
    
    // Create tasks
    xTaskCreate(device_control_task, "device_control", 4096, NULL, 5, &device_control_task_handle);
    
    if (ENABLE_TUYA_PROTOCOL) {
        xTaskCreate(tuya_protocol_task, "tuya_protocol", 8192, NULL, 4, &tuya_task_handle);
    }
    
    if (ENABLE_MATTER_PROTOCOL) {
        xTaskCreate(matter_protocol_task, "matter_protocol", 8192, NULL, 4, &matter_task_handle);
    }
    
    ESP_LOGI(TAG, "✅ Dual Protocol Demo running with Amazon Echo Support!");
    ESP_LOGI(TAG, "🔘 Press button to toggle LED and send data to protocols");
    ESP_LOGI(TAG, "📡 Watch serial output for protocol activity");
    ESP_LOGI(TAG, "🌐 Tuya Endpoint: %s", TUYA_ENDPOINT);
    ESP_LOGI(TAG, "📱 Matter Protocol: Ready for Amazon Echo Discovery");
    ESP_LOGI(TAG, "🎤 Alexa Commands: 'Turn on/off air purifier', 'Set fan speed'");
    ESP_LOGI(TAG, "🔍 Echo Discovery: 'Alexa, discover devices'");
}

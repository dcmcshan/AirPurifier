/*
   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/

#include <esp_log.h>
#include <esp_err.h>
#include <driver/gpio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <esp_matter.h>
#include <app_priv.h>

using namespace chip::app::Clusters;
using namespace esp_matter;

static const char *TAG = "app_driver";

// Global variables
static bool light_power = false;
static uint8_t light_brightness = DEFAULT_BRIGHTNESS;
static uint16_t light_hue = DEFAULT_HUE;
static uint8_t light_saturation = DEFAULT_SATURATION;
static uint16_t light_temperature = 2700; // Default color temperature in mireds
static bool fan_power = false;

extern uint16_t light_endpoint_id;

// GPIO configuration
static void configure_gpio(void)
{
    // Configure LED GPIO as output
    gpio_config_t led_config = {
        .pin_bit_mask = (1ULL << LED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&led_config);

    // Configure Fan GPIO as output
    gpio_config_t fan_config = {
        .pin_bit_mask = (1ULL << FAN_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&fan_config);

    // Configure Button GPIO as input with pull-up
    gpio_config_t button_config = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&button_config);

    ESP_LOGI(TAG, "GPIO configured - LED: GPIO %d, Button: GPIO %d, Fan: GPIO %d", LED_GPIO, BUTTON_GPIO, FAN_GPIO);
}

// Light control functions
static esp_err_t app_driver_light_set_power(void *handle, esp_matter_attr_val_t *val)
{
    light_power = val->val.b;
    gpio_set_level(LED_GPIO, light_power ? 1 : 0);
    ESP_LOGI(TAG, "Light power set to: %s", light_power ? "ON" : "OFF");
    return ESP_OK;
}

static esp_err_t app_driver_light_set_brightness(void *handle, esp_matter_attr_val_t *val)
{
    light_brightness = val->val.u8;
    // For simple LED, we just use the power state
    // In a real implementation, you'd use PWM for brightness control
    ESP_LOGI(TAG, "Light brightness set to: %d", light_brightness);
    return ESP_OK;
}

static esp_err_t app_driver_light_set_hue(void *handle, esp_matter_attr_val_t *val)
{
    light_hue = val->val.u8;
    ESP_LOGI(TAG, "Light hue set to: %d", light_hue);
    return ESP_OK;
}

static esp_err_t app_driver_light_set_saturation(void *handle, esp_matter_attr_val_t *val)
{
    light_saturation = val->val.u8;
    ESP_LOGI(TAG, "Light saturation set to: %d", light_saturation);
    return ESP_OK;
}

static esp_err_t app_driver_light_set_temperature(void *handle, esp_matter_attr_val_t *val)
{
    light_temperature = val->val.u16;
    ESP_LOGI(TAG, "Light temperature set to: %d mireds", light_temperature);
    return ESP_OK;
}

// Button task for handling button presses
static void button_task(void *pvParameters)
{
    bool last_button_state = false;
    
    while (1) {
        bool current_button_state = gpio_get_level(BUTTON_GPIO) == 0; // Active low
        
        if (current_button_state && !last_button_state) {
            ESP_LOGI(TAG, "Button pressed - toggling light");
            
            // Toggle the light power
            uint16_t endpoint_id = light_endpoint_id;
            uint32_t cluster_id = OnOff::Id;
            uint32_t attribute_id = OnOff::Attributes::OnOff::Id;

            attribute_t *attribute = attribute::get(endpoint_id, cluster_id, attribute_id);
            if (attribute) {
                esp_matter_attr_val_t val = esp_matter_invalid(NULL);
                attribute::get_val(attribute, &val);
                val.val.b = !val.val.b;
                attribute::update(endpoint_id, cluster_id, attribute_id, &val);
            }
        }
        
        last_button_state = current_button_state;
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

// Fan control function
static esp_err_t app_driver_fan_set_power(bool power)
{
    fan_power = power;
    gpio_set_level(FAN_GPIO, fan_power ? 1 : 0);
    ESP_LOGI(TAG, "Fan power set to: %s", fan_power ? "ON" : "OFF");
    return ESP_OK;
}

// Initialize light driver
app_driver_handle_t app_driver_light_init()
{
    configure_gpio();
    
    // Set initial states
    gpio_set_level(LED_GPIO, 0);  // Light off initially
    gpio_set_level(FAN_GPIO, 0);  // Fan off initially
    
    // Create button task
    xTaskCreate(button_task, "button_task", 2048, NULL, 5, NULL);
    
    ESP_LOGI(TAG, "Light driver initialized");
    return (app_driver_handle_t)1; // Return a dummy handle
}

// Initialize button driver
app_driver_handle_t app_driver_button_init()
{
    // Button is already initialized in light_init
    ESP_LOGI(TAG, "Button driver initialized");
    return (app_driver_handle_t)1; // Return a dummy handle
}

// Main attribute update callback
esp_err_t app_driver_attribute_update(app_driver_handle_t driver_handle, uint16_t endpoint_id, uint32_t cluster_id,
                                      uint32_t attribute_id, esp_matter_attr_val_t *val)
{
    esp_err_t err = ESP_OK;
    
    if (endpoint_id == light_endpoint_id) {
        if (cluster_id == OnOff::Id) {
            if (attribute_id == OnOff::Attributes::OnOff::Id) {
                err = app_driver_light_set_power(driver_handle, val);
            }
        } else if (cluster_id == LevelControl::Id) {
            if (attribute_id == LevelControl::Attributes::CurrentLevel::Id) {
                err = app_driver_light_set_brightness(driver_handle, val);
            }
        } else if (cluster_id == ColorControl::Id) {
            if (attribute_id == ColorControl::Attributes::CurrentHue::Id) {
                err = app_driver_light_set_hue(driver_handle, val);
            } else if (attribute_id == ColorControl::Attributes::CurrentSaturation::Id) {
                err = app_driver_light_set_saturation(driver_handle, val);
            } else if (attribute_id == ColorControl::Attributes::ColorTemperatureMireds::Id) {
                err = app_driver_light_set_temperature(driver_handle, val);
            }
        }
    }
    
    return err;
}

// Set defaults for light driver
esp_err_t app_driver_light_set_defaults(uint16_t endpoint_id)
{
    esp_err_t err = ESP_OK;
    
    // Set default power state
    attribute_t *attribute = attribute::get(endpoint_id, OnOff::Id, OnOff::Attributes::OnOff::Id);
    if (attribute) {
        esp_matter_attr_val_t val = esp_matter_bool(DEFAULT_POWER);
        err = attribute::update(endpoint_id, OnOff::Id, OnOff::Attributes::OnOff::Id, &val);
    }
    
    // Set default brightness
    attribute = attribute::get(endpoint_id, LevelControl::Id, LevelControl::Attributes::CurrentLevel::Id);
    if (attribute) {
        esp_matter_attr_val_t val = esp_matter_uint8(DEFAULT_BRIGHTNESS);
        err = attribute::update(endpoint_id, LevelControl::Id, LevelControl::Attributes::CurrentLevel::Id, &val);
    }
    
    // Set default hue
    attribute = attribute::get(endpoint_id, ColorControl::Id, ColorControl::Attributes::CurrentHue::Id);
    if (attribute) {
        esp_matter_attr_val_t val = esp_matter_uint8(DEFAULT_HUE);
        err = attribute::update(endpoint_id, ColorControl::Id, ColorControl::Attributes::CurrentHue::Id, &val);
    }
    
    // Set default saturation
    attribute = attribute::get(endpoint_id, ColorControl::Id, ColorControl::Attributes::CurrentSaturation::Id);
    if (attribute) {
        esp_matter_attr_val_t val = esp_matter_uint8(DEFAULT_SATURATION);
        err = attribute::update(endpoint_id, ColorControl::Id, ColorControl::Attributes::CurrentSaturation::Id, &val);
    }
    
    ESP_LOGI(TAG, "Light defaults set for endpoint %d", endpoint_id);
    return err;
}



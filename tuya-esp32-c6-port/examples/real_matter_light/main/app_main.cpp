/*
   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/

#include <esp_err.h>
#include <esp_log.h>
#include <nvs_flash.h>

#include <esp_matter.h>
#include <esp_matter_console.h>
#include <esp_matter_ota.h>

#include <app_priv.h>

#include <app/server/CommissioningWindowManager.h>
#include <app/server/Server.h>

static const char *TAG = "app_main";
uint16_t light_endpoint_id = 0;

using namespace esp_matter;
using namespace esp_matter::attribute;
using namespace esp_matter::endpoint;
using namespace chip::app::Clusters;

constexpr auto k_timeout_seconds = 300;

// Event callback for Matter events
static void app_event_cb(const ChipDeviceEvent *event, intptr_t arg)
{
    switch (event->Type) {
    case chip::DeviceLayer::DeviceEventType::kInterfaceIpAddressChanged:
        ESP_LOGI(TAG, "Interface IP Address changed");
        break;

    case chip::DeviceLayer::DeviceEventType::kCommissioningComplete:
        ESP_LOGI(TAG, "Commissioning complete - Device is now ready for Alexa discovery!");
        ESP_LOGI(TAG, "Say 'Alexa, discover devices' to find this light");
        break;

    case chip::DeviceLayer::DeviceEventType::kFailSafeTimerExpired:
        ESP_LOGI(TAG, "Commissioning failed, fail safe timer expired");
        break;

    case chip::DeviceLayer::DeviceEventType::kCommissioningSessionStarted:
        ESP_LOGI(TAG, "Commissioning session started");
        break;

    case chip::DeviceLayer::DeviceEventType::kCommissioningSessionStopped:
        ESP_LOGI(TAG, "Commissioning session stopped");
        break;

    case chip::DeviceLayer::DeviceEventType::kCommissioningWindowOpened:
        ESP_LOGI(TAG, "Commissioning window opened");
        ESP_LOGI(TAG, "Use the Matter QR code or manual code to commission this device");
        break;

    case chip::DeviceLayer::DeviceEventType::kCommissioningWindowClosed:
        ESP_LOGI(TAG, "Commissioning window closed");
        break;

    case chip::DeviceLayer::DeviceEventType::kFabricRemoved:
        {
            ESP_LOGI(TAG, "Fabric removed successfully");
            if (chip::Server::GetInstance().GetFabricTable().FabricCount() == 0)
            {
                chip::CommissioningWindowManager & commissionMgr = chip::Server::GetInstance().GetCommissioningWindowManager();
                constexpr auto kTimeoutSeconds = chip::System::Clock::Seconds16(k_timeout_seconds);
                if (!commissionMgr.IsCommissioningWindowOpen())
                {
                    CHIP_ERROR err = commissionMgr.OpenBasicCommissioningWindow(kTimeoutSeconds,
                                                    chip::CommissioningWindowAdvertisement::kDnssdOnly);
                    if (err != CHIP_NO_ERROR)
                    {
                        ESP_LOGE(TAG, "Failed to open commissioning window, err:%" CHIP_ERROR_FORMAT, err.Format());
                    }
                }
            }
        }
        break;

    case chip::DeviceLayer::DeviceEventType::kFabricWillBeRemoved:
        ESP_LOGI(TAG, "Fabric will be removed");
        break;

    case chip::DeviceLayer::DeviceEventType::kFabricUpdated:
        ESP_LOGI(TAG, "Fabric is updated");
        break;

    case chip::DeviceLayer::DeviceEventType::kFabricCommitted:
        ESP_LOGI(TAG, "Fabric is committed");
        break;

    default:
        break;
    }
}

// Identification callback for Matter Identify cluster
static esp_err_t app_identification_cb(identification::callback_type_t type, uint16_t endpoint_id, uint8_t effect_id,
                                       uint8_t effect_variant, void *priv_data)
{
    ESP_LOGI(TAG, "Identification callback: type: %u, effect: %u, variant: %u", type, effect_id, effect_variant);
    
    // Flash the LED for identification
    if (type == identification::START) {
        ESP_LOGI(TAG, "Device identification started - LED will flash");
        // In a real implementation, you'd start a blinking pattern
    } else if (type == identification::STOP) {
        ESP_LOGI(TAG, "Device identification stopped");
        // In a real implementation, you'd stop the blinking pattern
    }
    
    return ESP_OK;
}

// Attribute update callback for Matter clusters
static esp_err_t app_attribute_update_cb(attribute::callback_type_t type, uint16_t endpoint_id, uint32_t cluster_id,
                                         uint32_t attribute_id, esp_matter_attr_val_t *val, void *priv_data)
{
    esp_err_t err = ESP_OK;

    if (type == PRE_UPDATE) {
        /* Driver update */
        app_driver_handle_t driver_handle = (app_driver_handle_t)priv_data;
        err = app_driver_attribute_update(driver_handle, endpoint_id, cluster_id, attribute_id, val);
    }

    return err;
}

extern "C" void app_main()
{
    esp_err_t err = ESP_OK;

    /* Initialize the ESP NVS layer */
    nvs_flash_init();

    ESP_LOGI(TAG, "ESP32-C6 Real Matter Light Starting");
    ESP_LOGI(TAG, "This device will be discoverable by Alexa after commissioning");

    /* Initialize driver */
    app_driver_handle_t light_handle = app_driver_light_init();
    app_driver_handle_t button_handle = app_driver_button_init();

    /* Create a Matter node and add the mandatory Root Node device type on endpoint 0 */
    node::config_t node_config;
    node_config.iteration = 1;
    node_config.name = "ESP32-C6 Matter Light";

    // Create the Matter node
    node_t *node = node::create(&node_config, app_attribute_update_cb, app_identification_cb);
    if (node == nullptr) {
        ESP_LOGE(TAG, "Failed to create Matter node");
        return;
    }

    ESP_LOGI(TAG, "Matter node created successfully");

    // Create an extended color light endpoint with all Matter clusters
    extended_color_light::config_t light_config;
    light_config.on_off.on_off = DEFAULT_POWER;
    light_config.on_off_lighting.start_up_on_off = nullptr;
    light_config.level_control.current_level = DEFAULT_BRIGHTNESS;
    light_config.level_control.on_level = DEFAULT_BRIGHTNESS;
    light_config.level_control_lighting.start_up_current_level = DEFAULT_BRIGHTNESS;
    light_config.color_control.color_mode = (uint8_t)ColorControl::ColorMode::kColorTemperature;
    light_config.color_control.enhanced_color_mode = (uint8_t)ColorControl::ColorMode::kColorTemperature;
    light_config.color_control_color_temperature.startup_color_temperature_mireds = nullptr;

    // Create the extended color light endpoint
    endpoint_t *endpoint = extended_color_light::create(node, &light_config, ENDPOINT_FLAG_NONE, light_handle);
    if (endpoint == nullptr) {
        ESP_LOGE(TAG, "Failed to create extended color light endpoint");
        return;
    }

    light_endpoint_id = endpoint::get_id(endpoint);
    ESP_LOGI(TAG, "Extended color light created with endpoint_id %d", light_endpoint_id);

    /* Mark deferred persistence for some attributes that might be changed rapidly */
    attribute_t *current_level_attribute = attribute::get(light_endpoint_id, LevelControl::Id, LevelControl::Attributes::CurrentLevel::Id);
    if (current_level_attribute) {
        attribute::set_deferred_persistence(current_level_attribute);
    }

    attribute_t *current_x_attribute = attribute::get(light_endpoint_id, ColorControl::Id, ColorControl::Attributes::CurrentX::Id);
    if (current_x_attribute) {
        attribute::set_deferred_persistence(current_x_attribute);
    }
    
    attribute_t *current_y_attribute = attribute::get(light_endpoint_id, ColorControl::Id, ColorControl::Attributes::CurrentY::Id);
    if (current_y_attribute) {
        attribute::set_deferred_persistence(current_y_attribute);
    }
    
    attribute_t *color_temp_attribute = attribute::get(light_endpoint_id, ColorControl::Id, ColorControl::Attributes::ColorTemperatureMireds::Id);
    if (color_temp_attribute) {
        attribute::set_deferred_persistence(color_temp_attribute);
    }

    /* Matter start */
    err = esp_matter::start(app_event_cb);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start Matter, err:%d", err);
        return;
    }

    ESP_LOGI(TAG, "Matter stack started successfully");

    /* Starting driver with default values */
    app_driver_light_set_defaults(light_endpoint_id);

    ESP_LOGI(TAG, "Real Matter Light Ready!");
    ESP_LOGI(TAG, "Device Information:");
    ESP_LOGI(TAG, "  - Endpoint ID: %d", light_endpoint_id);
    ESP_LOGI(TAG, "  - Device Type: Extended Color Light");
    ESP_LOGI(TAG, "  - Supported Clusters: OnOff, LevelControl, ColorControl, Identify");
    ESP_LOGI(TAG, "  - LED GPIO: %d", LED_GPIO);
    ESP_LOGI(TAG, "  - Button GPIO: %d", BUTTON_GPIO);
    ESP_LOGI(TAG, "  - Fan GPIO: %d", FAN_GPIO);
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Commissioning Instructions:");
    ESP_LOGI(TAG, "  1. The device will automatically open a commissioning window");
    ESP_LOGI(TAG, "  2. Use the Matter QR code or manual code to commission");
    ESP_LOGI(TAG, "  3. After commissioning, say 'Alexa, discover devices'");
    ESP_LOGI(TAG, "  4. Alexa will find this light and you can control it with voice commands");
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Voice Commands:");
    ESP_LOGI(TAG, "  - 'Alexa, turn on the light'");
    ESP_LOGI(TAG, "  - 'Alexa, turn off the light'");
    ESP_LOGI(TAG, "  - 'Alexa, set brightness to 50%'");
    ESP_LOGI(TAG, "  - 'Alexa, set color temperature to warm'");
    ESP_LOGI(TAG, "  - 'Alexa, what's the status of the light?'");

    // Main loop
    while (true) {
        vTaskDelay(10000 / portTICK_PERIOD_MS);
    }
}



# Main component CMakeLists.txt

idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES 
        esp_wifi
        esp_event
        esp_netif
        esp_system
        nvs_flash
        freertos
        driver
        esp_timer
        esp_http_client
        json
)


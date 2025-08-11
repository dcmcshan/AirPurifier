idf_component_register(
    SRCS "tuya_mcu_driver.c"
    INCLUDE_DIRS "."
    REQUIRES 
        driver
        esp_timer
        esp_system
        esp_wifi
        esp_event
        esp_netif
        freertos
)


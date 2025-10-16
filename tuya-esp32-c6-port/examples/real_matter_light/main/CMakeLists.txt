idf_component_register(
    SRCS "app_main.cpp" "app_driver.cpp"
    INCLUDE_DIRS "."
    REQUIRES esp_matter esp_matter_console esp_matter_ota esp_matter_rainmaker esp_matter_bridge esp_matter_controller esp_matter_ota_provider
)



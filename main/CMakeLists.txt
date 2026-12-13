idf_component_register(SRCS "main.c"
                       INCLUDE_DIRS "."
                       REQUIRES nvs_flash esp_timer esp_rom esp_wifi esp_http_client mbedtls esp_driver_i2c esp_driver_gpio esp_driver_ledc esp_pm esp_https_ota bootloader_support app_update) #esp_lcd esp_netif

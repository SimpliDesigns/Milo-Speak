idf_component_register(SRCS startup.c config_merge.c INCLUDE_DIRS "." EMBED_FILES setup.html digits.pcm PRIV_REQUIRES esp_event esp_http_server esp_netif esp_wifi nvs_flash esp_driver_gpio esp_driver_i2s dns_server bootloader_support esp_timer mbedtls json)


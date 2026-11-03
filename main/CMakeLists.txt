idf_component_register(SRCS "src/main.c"
                    INCLUDE_DIRS "include"
                    REQUIRES driver esp_adc_cal esp_wifi nvs_flash esp_netif lwip esp_eth esp_event esp_system freertos)
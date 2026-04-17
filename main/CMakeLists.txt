idf_component_register(
    SRCS     
            "src/main.c"
            "src/c6_flasher_uart.c"
            "src/c6_flasher_sdio.c"
            "src/c6_status_led.c"
                
    PRIV_REQUIRES 
                    spi_flash
                    nvs_flash
                    esp_driver_gpio
                    esp_driver_uart
                    esp_driver_sdmmc
                    esp_timer
                    app_update
                    
    INCLUDE_DIRS "inc"
)

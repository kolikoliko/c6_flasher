#include <stdio.h>
#include "freertos/FreeRTOS.h" // FreeRTOS头文件
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "config.h"

#include "c6_flasher_uart.h"
#include "c6_flasher_sdio.h"
#include "c6_status_led.h"

static const char *TAG = "main";

#define C6_FLASHER_MARK_UNFLASHED true
#define C6_FLASHER_DEBUG false

// esptool.py --chip esp32p4 --port COM5 --baud 921600 write_flash --force 0xB20000 c6_fw_bin/bootloader.bin 0xB30000 c6_fw_bin/partition-table.bin 0xB31000 c6_fw_bin/ota_data_initial.bin 0xB40000 c6_fw_bin/network_adapter.bin
void app_main(void)
{

    esp_err_t nvs_ret = nvs_flash_init();
    if (nvs_ret == ESP_ERR_NVS_NO_FREE_PAGES || nvs_ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        nvs_ret = nvs_flash_init();
    }

    if (nvs_ret != ESP_OK)
    {
        ESP_LOGW(TAG, "NVS init failed (0x%x), one-time flash flag may not persist", nvs_ret);
    }

#if (C6_FLASHER_MARK_UNFLASHED == true)
    c6_flasher_mark_unflashed(); // 标记为未烧录状态
    vTaskDelay(pdMS_TO_TICKS(5000));
#endif

    if (c6_status_led_init() == ESP_OK)
    {
        if (c6_flasher_is_flashed())
        {
            c6_status_led_set_on();
        }
        else
        {
            c6_status_led_set_off();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Status LED init failed");
    }

    vTaskDelay(pdMS_TO_TICKS(3000)); // 3s进入烧录程序

#if (C6_FLASHER_DEBUG == false)
    xTaskCreatePinnedToCore(c6_flasher_sdio_task,
                            "c6_flasher_task",
                            8192,
                            NULL,
                            tskIDLE_PRIORITY + 2,
                            NULL,
                            0);

#endif

    while (1)
    {
        // 每秒帧率
        vTaskDelay(pdMS_TO_TICKS(5000)); // 10秒打印一次
    }
}

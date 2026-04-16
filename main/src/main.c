#include <stdio.h>
#include "freertos/FreeRTOS.h" // FreeRTOS头文件
#include "freertos/task.h"

#include "config.h"

#include "c6_flasher_uart.h"
#include "c6_flasher_sdio.h"

void app_main(void)
{
    vTaskDelay(pdMS_TO_TICKS(15000)); // 3s进入烧录程序


#if (C6_FLASHER_DEBUG == true)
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

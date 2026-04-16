#include "c6_flasher_uart.h"

#include <string.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/uart.h"
#include "esp_loader.h"
#include "esp_loader_io.h"
#include "esp32_port.h"

#include "esp_partition.h"
#include "config.h"

#define TAG "c6_flasher"

#define CONFIG_C6_BOOT_TRIGGER_PIN 33
#define CONFIG_C6_RESET_TRIGGER_PIN 54

// 是否打印C6中的日志，调试使用
#define C6_PRINTF_SWTICH true

#define HIGHER_BAUDRATE 460800
#define FLASH_BLOCK_SIZE 1024
#define PROGRESS_LOG_PERIOD_MS 5000

// tag 需要用真实长度替换 使用命令查看 Get-ChildItem .\c6_fw_bin\*.bin | Select-Object Name,Length
#define C6_BOOT_SIZE (24752)
#define C6_PART_SIZE (3072)
#define C6_OTA_SIZE (8192)
#define C6_APP_SIZE (1141072)

// 在 c6_fw_pkg 分区中的偏移
#define PKG_OFF_BOOT 0x00000
#define PKG_OFF_PART 0x10000
#define PKG_OFF_OTA 0x11000
#define PKG_OFF_APP 0x20000

// c6目标烧写地址，需要参考生成的partition表
#define C6_ADDR_BOOT 0x0000
#define C6_ADDR_PART 0x8000
#define C6_ADDR_OTA 0xD000
#define C6_ADDR_APP 0x10000

typedef struct
{
    const char *name;
    uint32_t pkg_offset;
    size_t size;
    uint32_t target_addr;
} c6_image_t;

// Max line size
#define BUF_LEN 128
#define C6_MONITOR_UART UART_NUM_2
static uint8_t buf[BUF_LEN] = {0};
void slave_monitor(void *arg)
{
#if (HIGHER_BAUDRATE != 115200)
    uart_flush_input(C6_MONITOR_UART);
    uart_flush(C6_MONITOR_UART);
    uart_set_baudrate(C6_MONITOR_UART, 115200);
#endif
    while (1)
    {
        int rxBytes = uart_read_bytes(C6_MONITOR_UART, buf, BUF_LEN - 1, 100 / portTICK_PERIOD_MS);
        if (rxBytes > 0)
        {
            buf[rxBytes] = '\0';
            printf("%s", buf);
        }
        else if (rxBytes < 0)
        {
            ESP_LOGW(TAG, "uart_read_bytes failed on monitor uart");
            vTaskDelay(pdMS_TO_TICKS(200));
        }
    }
}

static esp_loader_error_t connect_to_target_local(uint32_t higher_transmission_rate)
{
    esp_loader_connect_args_t connect_config = ESP_LOADER_CONNECT_DEFAULT();
    esp_loader_error_t err = esp_loader_connect(&connect_config);
    if (err != ESP_LOADER_SUCCESS)
    {
        ESP_LOGE(TAG, "Cannot connect to target, err=%d", err);
        return err;
    }

    if (higher_transmission_rate && esp_loader_get_target() != ESP8266_CHIP)
    {
#if defined(SERIAL_FLASHER_INTERFACE_UART) || defined(SERIAL_FLASHER_INTERFACE_USB)
        err = esp_loader_change_transmission_rate(higher_transmission_rate);
        if (err != ESP_LOADER_SUCCESS)
        {
            ESP_LOGE(TAG, "Cannot change target baudrate, err=%d", err);
            return err;
        }

        err = loader_port_change_transmission_rate(higher_transmission_rate);
        if (err != ESP_LOADER_SUCCESS)
        {
            ESP_LOGE(TAG, "Cannot change host baudrate, err=%d", err);
            return err;
        }
#else
        ESP_LOGW(TAG, "Current serial flasher interface does not support baudrate switch, keep default");
#endif
    }

    return ESP_LOADER_SUCCESS;
}

static esp_err_t flash_image_from_pkg(const esp_partition_t *pkg, const c6_image_t *img)
{
    uint8_t payload[FLASH_BLOCK_SIZE];
    size_t aligned_size = (img->size + 3U) & ~3U;
    size_t sent = 0;
    TickType_t last_log_tick = xTaskGetTickCount();

    if ((img->pkg_offset + img->size) > pkg->size)
    {
        ESP_LOGE(TAG, "%s out of c6_fw_pkg partition range", img->name);
        return ESP_ERR_INVALID_SIZE;
    }

    esp_loader_error_t lerr = esp_loader_flash_start(img->target_addr, aligned_size, FLASH_BLOCK_SIZE);
    if (lerr != ESP_LOADER_SUCCESS)
    {
        ESP_LOGE(TAG, "flash_start failed for %s, err=%d", img->name, lerr);
        return ESP_FAIL;
    }

    while (sent < aligned_size)
    {
        size_t to_send = (aligned_size - sent > FLASH_BLOCK_SIZE) ? FLASH_BLOCK_SIZE : (aligned_size - sent);
        size_t real_left = (sent < img->size) ? (img->size - sent) : 0;
        size_t real_read = (real_left > to_send) ? to_send : real_left;

        if (real_read > 0)
        {
            esp_err_t err = esp_partition_read(pkg, img->pkg_offset + sent, payload, real_read);
            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "Partition read failed for %s at +0x%lx, err=0x%x",
                         img->name, (unsigned long)sent, err);
                return err;
            }
        }

        if (real_read < to_send)
        {
            memset(payload + real_read, 0xFF, to_send - real_read);
        }

        lerr = esp_loader_flash_write(payload, to_send);
        if (lerr != ESP_LOADER_SUCCESS)
        {
            ESP_LOGE(TAG, "flash_write failed for %s at +0x%lx, err=%d",
                     img->name, (unsigned long)sent, lerr);
            return ESP_FAIL;
        }

        sent += to_send;

        TickType_t now_tick = xTaskGetTickCount();
        if ((now_tick - last_log_tick) >= pdMS_TO_TICKS(PROGRESS_LOG_PERIOD_MS))
        {
            uint32_t percent = (uint32_t)((sent * 100U) / aligned_size);
            ESP_LOGI(TAG, "%s progress: %lu%% (%lu/%lu)",
                     img->name,
                     (unsigned long)percent,
                     (unsigned long)sent,
                     (unsigned long)aligned_size);
            last_log_tick = now_tick;
        }
    }

    ESP_LOGI(TAG, "%s progress: 100%% (%lu/%lu)",
             img->name,
             (unsigned long)aligned_size,
             (unsigned long)aligned_size);

    ESP_LOGI(TAG, "%s flashed done", img->name);
    return ESP_OK;
}

void c6_flasher_task(void *arg)
{
    (void)arg;
    ESP_LOGI(TAG, "C6 flasher task started");

    const loader_esp32_config_t config = {
        .baud_rate = HIGHER_BAUDRATE,
        .uart_port = UART_NUM_2,
        .uart_rx_pin = CONFIG_C6_UART_RX_PIN,
        .uart_tx_pin = CONFIG_C6_UART_TX_PIN,
        .reset_trigger_pin = CONFIG_C6_RESET_TRIGGER_PIN,
        .gpio0_trigger_pin = CONFIG_C6_BOOT_TRIGGER_PIN,
    };

    if (loader_port_esp32_init(&config) != ESP_LOADER_SUCCESS)
    {
        ESP_LOGE(TAG, "serial initialization failed");
        vTaskDelete(NULL);
        return;
    }

    if (connect_to_target_local(HIGHER_BAUDRATE) == ESP_LOADER_SUCCESS)
    {
        esp_err_t err;
        const esp_partition_t *pkg = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, 0x41, "c6_fw_pkg");
        const c6_image_t images[] = {
            {"bootloader", PKG_OFF_BOOT, C6_BOOT_SIZE, C6_ADDR_BOOT},
            {"partition", PKG_OFF_PART, C6_PART_SIZE, C6_ADDR_PART},
            {"otadata", PKG_OFF_OTA, C6_OTA_SIZE, C6_ADDR_OTA},
            {"app", PKG_OFF_APP, C6_APP_SIZE, C6_ADDR_APP},
        };

        if (pkg == NULL)
        {
            ESP_LOGE(TAG, "Partition c6_fw_pkg not found");
            vTaskDelete(NULL);
            return;
        }

        for (size_t i = 0; i < (sizeof(images) / sizeof(images[0])); ++i)
        {
            err = flash_image_from_pkg(pkg, &images[i]);
            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "Flashing failed at image %s", images[i].name);
                vTaskDelete(NULL);
                return;
            }
        }

        esp_loader_reset_target();
        // Delay for skipping the boot message of the targets
        vTaskDelay(100 / portTICK_PERIOD_MS);

#if (C6_PRINTF_SWTICH == true)
        // Forward slave's serial output
        ESP_LOGI(TAG, "********************************************");
        ESP_LOGI(TAG, "*** Logs below are print from slave .... ***");
        ESP_LOGI(TAG, "********************************************");
        xTaskCreate(slave_monitor, "slave_monitor", 2048, NULL, configMAX_PRIORITIES - 1, NULL);
#endif
    }
    else
    {
        ESP_LOGE(TAG, "Connect to C6 failed");
    }

    ESP_LOGI(TAG, "C6 flasher task completed");
    vTaskDelete(NULL);
}
#include "c6_flasher_sdio.h"

#include <string.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "driver/uart.h"
#include "driver/sdmmc_host.h"
#include "esp_loader.h"
#include "esp_loader_io.h"
#include "esp32_sdio_port.h"
// #include "esp_wifi_remote.h"
// #include "esp_hosted.h"

#include "esp_partition.h"
#include "nvs.h"
#include "config.h"
#include "c6_status_led.h"

#define TAG "c6_flasher_sdio"
#define C6_FLASH_NVS_NAMESPACE "c6_flasher"
#define C6_FLASH_NVS_KEY_DONE "flash_done"
#define C6_FLASH_NVS_KEY_VERSION "fw_ver"
#define C6_FLASH_FW_VERSION_MAX_LEN 32

// 是否打印C6中的日志，调试使用
#define C6_SDIO_PRINTF_SWITCH false

#define FLASH_BLOCK_SIZE 1024
#define PROGRESS_LOG_PERIOD_MS 1000

// 需要用真实长度替换，命令查看：Get-ChildItem .\c6_fw_bin\*.bin | Select-Object Name,Length
#define C6_BOOT_SIZE (23712)
#define C6_PART_SIZE (3072)
#define C6_OTA_SIZE (8192)
#define C6_APP_SIZE (1162352)

// 在 c6_fw_pkg 分区中的偏移
// 必须先刷写进去 esptool.py --chip esp32p4 --port COM7 --baud 921600 write_flash --force 0xB20000 c6_fw_bin/bootloader.bin 0xB30000 c6_fw_bin/partition-table.bin 0xB31000 c6_fw_bin/ota_data_initial.bin 0xB40000 c6_fw_bin/network_adapter.bin
#define PKG_OFF_BOOT 0x00000
#define PKG_OFF_PART 0x10000
#define PKG_OFF_OTA 0x11000
#define PKG_OFF_APP 0x20000

// C6 目标烧写地址（来自 C6 分区表）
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

#define BUF_LEN 128

static uint8_t s_buf[BUF_LEN] = {0};

static bool c6_flash_is_done(void)
{
    nvs_handle_t nvs_handle;
    uint8_t done = 0;
    esp_err_t err = nvs_open(C6_FLASH_NVS_NAMESPACE, NVS_READONLY, &nvs_handle);
    if (err == ESP_ERR_NVS_NOT_FOUND)
    {
        return false;
    }
    if (err != ESP_OK)
    {
        ESP_LOGW(TAG, "nvs_open(readonly) failed: 0x%x", err);
        return false;
    }

    err = nvs_get_u8(nvs_handle, C6_FLASH_NVS_KEY_DONE, &done);
    nvs_close(nvs_handle);

    if (err == ESP_ERR_NVS_NOT_FOUND)
    {
        return false;
    }
    if (err != ESP_OK)
    {
        ESP_LOGW(TAG, "nvs_get_u8 failed: 0x%x", err);
        return false;
    }

    return (done == 1U);
}

static bool c6_flash_get_saved_version(char *version_buf, size_t buf_len)
{
    nvs_handle_t nvs_handle;
    size_t required = 0;
    esp_err_t err = nvs_open(C6_FLASH_NVS_NAMESPACE, NVS_READONLY, &nvs_handle);
    if (err != ESP_OK)
    {
        if (err != ESP_ERR_NVS_NOT_FOUND)
        {
            ESP_LOGW(TAG, "nvs_open(readonly) failed when read fw_ver: 0x%x", err);
        }
        return false;
    }

    err = nvs_get_str(nvs_handle, C6_FLASH_NVS_KEY_VERSION, NULL, &required);
    if (err != ESP_OK)
    {
        nvs_close(nvs_handle);
        if (err != ESP_ERR_NVS_NOT_FOUND)
        {
            ESP_LOGW(TAG, "nvs_get_str(size) failed: 0x%x", err);
        }
        return false;
    }

    if (required == 0 || required > buf_len)
    {
        nvs_close(nvs_handle);
        ESP_LOGW(TAG, "stored fw_ver length invalid: %lu", (unsigned long)required);
        return false;
    }

    err = nvs_get_str(nvs_handle, C6_FLASH_NVS_KEY_VERSION, version_buf, &required);
    nvs_close(nvs_handle);

    if (err != ESP_OK)
    {
        ESP_LOGW(TAG, "nvs_get_str(value) failed: 0x%x", err);
        return false;
    }

    return true;
}

static bool c6_flash_is_target_version(void)
{
    char stored_version[C6_FLASH_FW_VERSION_MAX_LEN] = {0};
    if (!c6_flash_get_saved_version(stored_version, sizeof(stored_version)))
    {
        return false;
    }
    return (strcmp(stored_version, C6_TARGET_FW_VERSION) == 0);
}

bool c6_flasher_is_flashed(void)
{
    return c6_flash_is_done() && c6_flash_is_target_version();
}

static esp_err_t c6_flash_set_done_and_version(const char *version)
{
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(C6_FLASH_NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "nvs_open(readwrite) failed: 0x%x", err);
        return err;
    }

    err = nvs_set_u8(nvs_handle, C6_FLASH_NVS_KEY_DONE, 1U);
    if (err == ESP_OK)
    {
        err = nvs_set_str(nvs_handle, C6_FLASH_NVS_KEY_VERSION, version);
    }
    if (err == ESP_OK)
    {
        err = nvs_commit(nvs_handle);
    }
    nvs_close(nvs_handle);

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to persist flash status/version: 0x%x", err);
    }
    return err;
}

esp_err_t c6_flasher_mark_unflashed(void)
{
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(C6_FLASH_NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "nvs_open(readwrite) failed when clear flash_done: 0x%x", err);
        return err;
    }

    err = nvs_set_u8(nvs_handle, C6_FLASH_NVS_KEY_DONE, 0U);
    if (err == ESP_OK)
    {
        esp_err_t erase_err = nvs_erase_key(nvs_handle, C6_FLASH_NVS_KEY_VERSION);
        if (erase_err != ESP_OK && erase_err != ESP_ERR_NVS_NOT_FOUND)
        {
            err = erase_err;
        }
    }
    if (err == ESP_OK)
    {
        err = nvs_commit(nvs_handle);
    }
    nvs_close(nvs_handle);

    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "flash_done flag cleared (set to unflashed)");
    }
    else
    {
        ESP_LOGE(TAG, "Failed to clear flash_done flag: 0x%x", err);
    }

    return err;
}

#if (C6_SDIO_PRINTF_SWITCH == true)
static void c6_sdio_slave_monitor(void *arg)
{
    (void)arg;

    // Initialize UART
    uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
        .source_clk = UART_SCLK_DEFAULT,
#endif
    };
    (void)uart_config;

    // ESP_ERROR_CHECK(uart_param_config(CONFIG_C6_UART_NUM, &uart_config));

    // ESP_ERROR_CHECK(uart_set_pin(CONFIG_C6_UART_NUM, CONFIG_C6_UART_TX_PIN, CONFIG_C6_UART_RX_PIN,
    //                              UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    // ESP_ERROR_CHECK(uart_driver_install(CONFIG_C6_UART_NUM, BUF_LEN * 4, BUF_LEN * 4, 0, NULL, 0));
    while (1)
    {
        int rx_bytes = uart_read_bytes(CONFIG_C6_UART_NUM, s_buf, BUF_LEN - 1, 100 / portTICK_PERIOD_MS);
        if (rx_bytes > 0)
        {
            s_buf[rx_bytes] = '\0';
            printf("%s", s_buf);
        }
        else if (rx_bytes < 0)
        {
            ESP_LOGW(TAG, "uart_read_bytes failed on monitor uart");
            vTaskDelay(pdMS_TO_TICKS(200));
        }
    }
}
#endif

static esp_loader_error_t connect_to_target_sdio(void)
{
    esp_loader_connect_args_t connect_config = ESP_LOADER_CONNECT_DEFAULT();
    esp_loader_error_t err = esp_loader_connect(&connect_config);
    if (err != ESP_LOADER_SUCCESS)
    {
        ESP_LOGE(TAG, "Cannot connect to target by SDIO, err=%d", err);
        return err;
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

// static void stop_hosted_and_release_sdio(void)
// {
//     esp_err_t err;
//     sdmmc_host_state_t state = {0};

//     err = esp_wifi_remote_stop();
//     if (err != ESP_OK)
//     {
//         ESP_LOGW(TAG, "esp_wifi_remote_stop ret=0x%x", err);
//     }

//     err = esp_wifi_remote_deinit();
//     if (err != ESP_OK)
//     {
//         ESP_LOGW(TAG, "esp_wifi_remote_deinit ret=0x%x", err);
//     }

//     int hosted_ret = esp_hosted_deinit();
//     if (hosted_ret != ESP_OK)
//     {
//         ESP_LOGW(TAG, "esp_hosted_deinit ret=%d", hosted_ret);
//     }

//     vTaskDelay(pdMS_TO_TICKS(100));

//     err = sdmmc_host_get_state(&state);
//     if (err == ESP_OK && state.host_initialized)
//     {
//         err = sdmmc_host_deinit();
//         if (err != ESP_OK)
//         {
//             ESP_LOGW(TAG, "sdmmc_host_deinit ret=0x%x", err);
//         }
//     }
// }

void c6_flasher_sdio_task(void *arg)
{
    (void)arg;
    ESP_LOGI(TAG, "C6 SDIO flasher task started");

    bool flash_done = c6_flash_is_done();
    bool version_match = c6_flash_is_target_version();

    if (flash_done && version_match)
    {
        c6_status_led_set_on();
        ESP_LOGI(TAG, "flash_done=1 and fw_ver=%s, skip C6 flashing", C6_TARGET_FW_VERSION);
        vTaskDelete(NULL);
        return;
    }

    if (!flash_done)
    {
        ESP_LOGI(TAG, "flash_done flag is not set, C6 flashing required");
    }
    else
    {
        char stored_version[C6_FLASH_FW_VERSION_MAX_LEN] = {0};
        if (c6_flash_get_saved_version(stored_version, sizeof(stored_version)))
        {
            ESP_LOGI(TAG, "fw_ver mismatch (stored=%s, target=%s), C6 flashing required",
                     stored_version, C6_TARGET_FW_VERSION);
        }
        else
        {
            ESP_LOGI(TAG, "fw_ver missing/invalid, C6 flashing required (target=%s)", C6_TARGET_FW_VERSION);
        }
    }

    c6_status_led_set_blink(400);

    // 先停 hosted 上层，再释放 SDMMC host，避免竞争后又被重新拉起
    // stop_hosted_and_release_sdio();

    const loader_esp32_sdio_config_t config = {
        .slot = CONFIG_C6_SDIO_SLOT,
        .max_freq_khz = SDMMC_FREQ_DEFAULT,
        .reset_trigger_pin = CONFIG_C6_RESET_TRIGGER_PIN,
        .boot_pin = CONFIG_C6_SDIO_BOOT_PIN,
        .bus_width = SDIO_4BIT,
        .sdio_d0_pin = CONFIG_C6_SDIO_D0_PIN,
        .sdio_d1_pin = CONFIG_C6_SDIO_D1_PIN,
        .sdio_d2_pin = CONFIG_C6_SDIO_D2_PIN,
        .sdio_d3_pin = CONFIG_C6_SDIO_D3_PIN,
        .sdio_clk_pin = CONFIG_C6_SDIO_CLK_PIN,
        .sdio_cmd_pin = CONFIG_C6_SDIO_CMD_PIN,
    };

    if (loader_port_esp32_sdio_init(&config) != ESP_LOADER_SUCCESS)
    {
        ESP_LOGE(TAG, "SDIO initialization failed");
        c6_status_led_set_off();
        vTaskDelete(NULL);
        return;
    }

    if (connect_to_target_sdio() == ESP_LOADER_SUCCESS)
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
            loader_port_esp32_sdio_deinit();
            c6_status_led_set_off();
            vTaskDelete(NULL);
            return;
        }

        for (size_t i = 0; i < (sizeof(images) / sizeof(images[0])); ++i)
        {
            err = flash_image_from_pkg(pkg, &images[i]);
            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "Flashing failed at image %s", images[i].name);
                loader_port_esp32_sdio_deinit();
                c6_status_led_set_off();
                vTaskDelete(NULL);
                return;
            }
        }

        if (c6_flash_set_done_and_version(C6_TARGET_FW_VERSION) == ESP_OK)
        {
            ESP_LOGI(TAG, "flash_done flag and fw_ver=%s saved to NVS", C6_TARGET_FW_VERSION);
        }
        else
        {
            ESP_LOGW(TAG, "C6 flash succeeded, but flash status/version was not saved");
        }

        esp_loader_reset_target();
        loader_port_esp32_sdio_deinit();
        vTaskDelay(100 / portTICK_PERIOD_MS);

        ESP_LOGI(TAG, "C6 SDIO flasher task completed");
        c6_status_led_set_on();

#if (C6_SDIO_PRINTF_SWITCH == true)
        ESP_LOGI(TAG, "********************************************");
        ESP_LOGI(TAG, "*** Logs below are print from slave .... ***");
        ESP_LOGI(TAG, "********************************************");
        xTaskCreate(c6_sdio_slave_monitor, "c6_sdio_monitor", 2048, NULL, configMAX_PRIORITIES - 1, NULL);
#endif

        // ESP_LOGI(TAG, "P4 will restart in 5 seconds...");
        // vTaskDelay(pdMS_TO_TICKS(5000));
        // esp_restart();
    }
    else
    {
        ESP_LOGE(TAG, "Connect to C6 by SDIO failed");
        loader_port_esp32_sdio_deinit();
        c6_status_led_set_off();
    }

    vTaskDelete(NULL);
}
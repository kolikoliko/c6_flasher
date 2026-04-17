#include "c6_status_led.h"

#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "config.h"

#define TAG "c6_status_led"
#define LED_DEFAULT_BLINK_PERIOD_MS 400U
#define LED_CTRL_TASK_STACK 2048
#define LED_CTRL_TASK_PRIO (tskIDLE_PRIORITY + 1)

typedef enum
{
    C6_LED_MODE_OFF = 0,
    C6_LED_MODE_ON,
    C6_LED_MODE_BLINK,
} c6_led_mode_t;

static volatile c6_led_mode_t s_led_mode = C6_LED_MODE_OFF;
static volatile uint32_t s_blink_period_ms = LED_DEFAULT_BLINK_PERIOD_MS;
static bool s_led_inited = false;

static inline void c6_led_drive(bool on)
{
    // LED另一端接3V3，GPIO下拉导通，属于低电平点亮。
    gpio_set_level(CONFIG_LED0_GPIO_PIN, on ? 0 : 1);
}

static void c6_led_ctrl_task(void *arg)
{
    (void)arg;
    bool blink_on = false;

    while (1)
    {
        c6_led_mode_t mode = s_led_mode;
        if (mode == C6_LED_MODE_ON)
        {
            c6_led_drive(true);
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        if (mode == C6_LED_MODE_OFF)
        {
            c6_led_drive(false);
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        uint32_t period_ms = s_blink_period_ms;
        if (period_ms < 40U)
        {
            period_ms = 40U;
        }

        blink_on = !blink_on;
        c6_led_drive(blink_on);
        vTaskDelay(pdMS_TO_TICKS(period_ms / 2U));
    }
}

esp_err_t c6_status_led_init(void)
{
    if (s_led_inited)
    {
        return ESP_OK;
    }

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << CONFIG_LED0_GPIO_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    esp_err_t err = gpio_config(&io_conf);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "gpio_config failed: 0x%x", err);
        return err;
    }

    c6_led_drive(false);

    BaseType_t ok = xTaskCreate(c6_led_ctrl_task,
                                "c6_led_ctrl",
                                LED_CTRL_TASK_STACK,
                                NULL,
                                LED_CTRL_TASK_PRIO,
                                NULL);
    if (ok != pdPASS)
    {
        ESP_LOGE(TAG, "create led task failed");
        return ESP_FAIL;
    }

    s_led_inited = true;
    return ESP_OK;
}

void c6_status_led_set_off(void)
{
    s_led_mode = C6_LED_MODE_OFF;
}

void c6_status_led_set_on(void)
{
    s_led_mode = C6_LED_MODE_ON;
}

void c6_status_led_set_blink(uint32_t period_ms)
{
    s_blink_period_ms = period_ms;
    s_led_mode = C6_LED_MODE_BLINK;
}

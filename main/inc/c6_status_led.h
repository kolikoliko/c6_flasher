#ifndef C6_STATUS_LED_H
#define C6_STATUS_LED_H

#include <stdint.h>
#include "esp_err.h"

esp_err_t c6_status_led_init(void);
void c6_status_led_set_off(void);
void c6_status_led_set_on(void);
void c6_status_led_set_blink(uint32_t period_ms);

#endif

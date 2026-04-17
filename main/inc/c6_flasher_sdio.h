#ifndef C6_FLASHER_SDIO_H
#define C6_FLASHER_SDIO_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

void c6_flasher_sdio_task(void *arg);
esp_err_t c6_flasher_mark_unflashed(void);
bool c6_flasher_is_flashed(void);

#endif
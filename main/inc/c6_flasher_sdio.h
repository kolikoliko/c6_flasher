#ifndef C6_FLASHER_SDIO_H
#define C6_FLASHER_SDIO_H

#include <stdint.h>
#include "esp_err.h"

void c6_flasher_sdio_task(void *arg);
esp_err_t c6_flasher_mark_unflashed(void);

#endif
/**
 * @file config.h
 * @brief 编译调试相关的宏定义和全局变量声明
 *
 * 本文件包含用于编译调试的宏定义以及全局变量声明。
 * 适用于项目的全局配置和调试开关。
 */

#ifndef __CONFIG_H__
#define __CONFIG_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "esp_timer.h"

// 目标 C6 固件版本：仅当已烧录且版本一致时才跳过烧录
#ifndef C6_TARGET_FW_VERSION
#define C6_TARGET_FW_VERSION "RFTest_V106_4cc3bb5_20250909"
#endif

// 调试串口引脚
#define CONFIG_C6_UART_NUM UART_NUM_2
#define CONFIG_C6_UART_TX_PIN 43
#define CONFIG_C6_UART_RX_PIN 44

// led指示灯
#define CONFIG_LED0_GPIO_PIN 45

// P4 -> C6 SDIO 引脚（参考 esp32_sdio_example）
#define board_type 2

#if (board_type == 1)
#define CONFIG_C6_SDIO_SLOT SDMMC_HOST_SLOT_1
#define CONFIG_C6_SDIO_BOOT_PIN 32
#define CONFIG_C6_SDIO_D0_PIN 14
#define CONFIG_C6_SDIO_D1_PIN 15
#define CONFIG_C6_SDIO_D2_PIN 16
#define CONFIG_C6_SDIO_D3_PIN 17
#define CONFIG_C6_SDIO_CLK_PIN 18
#define CONFIG_C6_SDIO_CMD_PIN 19
#define CONFIG_C6_RESET_TRIGGER_PIN 54
#elif (board_type == 2)
#define CONFIG_C6_SDIO_SLOT SDMMC_HOST_SLOT_1
#define CONFIG_C6_SDIO_BOOT_PIN 33
#define CONFIG_C6_SDIO_D0_PIN 29
#define CONFIG_C6_SDIO_D1_PIN 28
#define CONFIG_C6_SDIO_D2_PIN 27
#define CONFIG_C6_SDIO_D3_PIN 26
#define CONFIG_C6_SDIO_CLK_PIN 30
#define CONFIG_C6_SDIO_CMD_PIN 31
#define CONFIG_C6_RESET_TRIGGER_PIN 39
#endif

#ifdef __cplusplus
}
#endif

#endif

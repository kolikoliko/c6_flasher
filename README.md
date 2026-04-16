# p2c_flash
## 项目概述
本项目用于使用p4给c6烧录固件的情况



## 操作流程

### 1. 检查引脚

在c6_flasher_sdio.c里面检查sdio引脚配置

```c
#define CONFIG_C6_SDIO_SLOT SDMMC_HOST_SLOT_1
#define CONFIG_C6_SDIO_BOOT_PIN 33
#define CONFIG_C6_SDIO_D0_PIN 29
#define CONFIG_C6_SDIO_D1_PIN 28
#define CONFIG_C6_SDIO_D2_PIN 27
#define CONFIG_C6_SDIO_D3_PIN 26
#define CONFIG_C6_SDIO_CLK_PIN 30
#define CONFIG_C6_SDIO_CMD_PIN 31
#define CONFIG_C6_RESET_TRIGGER_PIN 39
```



### 2.将c6固件烧录进p4的flash当中

已经刷写过可以不需要重复

```shel
# 擦除
esptool.py --chip esp32p4 --port COM5 --baud 921600 erase_region 0xB20000 0x200000
# 刷写
esptool.py --chip esp32p4 --port COM5 --baud 921600 write_flash --force 0xB20000 c6_fw_bin/bootloader.bin 0xB30000 c6_fw_bin/partition-table.bin 0xB31000 c6_fw_bin/ota_data_initial.bin 0xB40000 c6_fw_bin/network_adapter.bin
```



### 3.编译烧录p4程序

程序会在3s后启动烧录P4程序

完成



更完整的路线参考document文件下的p4烧录c6文档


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

    // #define DEBUG_TASK_ONLY // 仅运行调试任务，注释则运行主任务

#define MOTOR_SAVE                  // 是否开启安全保护，定义则开启
#define MOTOR_TYPE HW01             // 定义电机类型，RS02（灵足电机）/ HW01（自研电机）
#define BLE_42_FEATURE_SUPPORT TRUE // 是否支持蓝牙4.2特性,如果使用蓝牙5.0则定义为FALSE

#define BOARD_VERSION 4 // 定义主控板版本，1：功能样机V2.0版  2：功能样机V3.0版  3：功能样机V3.1版

// 调试开关
#define DEBUG_WIFI
// #define DEBUG_CSV
// #define DEBUG_MOTOR
#define C6_FLASHER_DEBUG true // 是否开启C6烧录任务

// 是否使用电池的CAN数据作为系统电压
#define USE_CAN_BAT
#ifndef USE_CAN_BAT
#define USE_ADC_BAT
#endif

    extern int8_t host_slave_time_sync_check; // 主从机时间同步标志检测位

    /******** 引脚定义相关  ***************/
/******** 引脚定义相关  ***************/

#if defined (BOARD_VERSION) && BOARD_VERSION == 1

#define CONFIG_LED0_GPIO_PIN           7

#define CONFIG_MOTOR_LEFT_GPIO_PIN     49
#define CONFIG_MOTOR_RIGHT_GPIO_PIN    40

#define CONFIG_GPIO_OUTPUT_PA_PIN      26

#define CONFIG_I2C_NUM                 I2C_NUM_0
#define CONFIG_I2C0_SCL_PIN            32
#define CONFIG_I2C0_SDA_PIN            33

#define CONFIG_I2S_NUM                 I2S_NUM_0
#define CONFIG_I2S0_MCK_PIN            31
#define CONFIG_I2S0_SCK_PIN            30
#define CONFIG_I2S0_WS_PIN             28
#define CONFIG_I2S0_DO_PIN             27
#define CONFIG_I2S0_DI_PIN             29

#define CONFIG_CAN0_TX_PIN             52
#define CONFIG_CAN0_RX_PIN             51

#define CONFIG_IMU_UART_NUM            UART_NUM_1
#define CONFIG_IMU_UART_TX_PIN         45
#define CONFIG_IMU_UART_RX_PIN         44

#elif defined (BOARD_VERSION) && BOARD_VERSION == 2

#define CONFIG_GPIO_BAT_HOLD_ON_PIN    39 // 控制一键启动电路的引脚
#define CONFIG_GPIO_BAT_PIN            42 // 右按键检测引脚

#define CONFIG_LED0_GPIO_PIN           6

#define CONFIG_MOTOR_LEFT_GPIO_PIN     47
#define CONFIG_MOTOR_RIGHT_GPIO_PIN    40

#define CONFIG_GPIO_OUTPUT_PA_PIN      22

#define CONFIG_I2C_NUM                 I2C_NUM_0
#define CONFIG_I2C0_SCL_PIN            31
#define CONFIG_I2C0_SDA_PIN            33

#define CONFIG_I2S_NUM                 I2S_NUM_0
#define CONFIG_I2S0_MCK_PIN            30
#define CONFIG_I2S0_SCK_PIN            29
#define CONFIG_I2S0_WS_PIN             27
#define CONFIG_I2S0_DO_PIN             26
#define CONFIG_I2S0_DI_PIN             28

#define CONFIG_CAN0_TX_PIN             23
#define CONFIG_CAN0_RX_PIN             20

#define CONFIG_IMU_UART_NUM            UART_NUM_1
#define CONFIG_IMU_UART_TX_PIN         46
#define CONFIG_IMU_UART_RX_PIN         45

#define CONFIG_BATTERY_VOL_ADC_NUM     ADC_UNIT_2
#define CONFIG_BATTERY_VOL_ADC_CHANNEL ADC_CHANNEL_0
#define CONFIG_BATTERY_VOLTAGE_ADC_PIN 49

#define CONFIG_C6_UART_NUM UART_NUM_2
#define CONFIG_C6_UART_TX_PIN 25
#define CONFIG_C6_UART_RX_PIN 26
#define CONFIG_C6_BOOT_TRIGGER_PIN 32
#define CONFIG_C6_RESET_TRIGGER_PIN 54


#elif defined (BOARD_VERSION) && BOARD_VERSION == 3

#define CONFIG_GPIO_BAT_HOLD_ON_PIN    41 // 控制一键启动电路的引脚
#define CONFIG_GPIO_BAT_PIN            39 // 右按键检测引脚

#define CONFIG_LED0_GPIO_PIN           7

#define CONFIG_MOTOR_LEFT_GPIO_PIN     49
#define CONFIG_MOTOR_RIGHT_GPIO_PIN    40

#define CONFIG_GPIO_OUTPUT_PA_PIN      26

#define CONFIG_I2C_NUM                 I2C_NUM_0
#define CONFIG_I2C0_SCL_PIN            32
#define CONFIG_I2C0_SDA_PIN            33

#define CONFIG_I2S_NUM                 I2S_NUM_0
#define CONFIG_I2S0_MCK_PIN            31
#define CONFIG_I2S0_SCK_PIN            30
#define CONFIG_I2S0_WS_PIN             28
#define CONFIG_I2S0_DO_PIN             27
#define CONFIG_I2S0_DI_PIN             29

#define CONFIG_CAN0_TX_PIN             52
#define CONFIG_CAN0_RX_PIN             51

#define CONFIG_IMU_UART_NUM            UART_NUM_1
#define CONFIG_IMU_UART_TX_PIN         44
#define CONFIG_IMU_UART_RX_PIN         45

#define CONFIG_BATTERY_VOL_ADC_NUM     ADC_UNIT_1
#define CONFIG_BATTERY_VOL_ADC_CHANNEL ADC_CHANNEL_6
#define CONFIG_BATTERY_VOLTAGE_ADC_PIN 22


#elif defined (BOARD_VERSION) && BOARD_VERSION == 4

#define CONFIG_GPIO_BAT_HOLD_ON_PIN    17 // 控制一键启动电路的引脚
#define CONFIG_GPIO_BAT_PIN            16 // 右按键检测引脚

#define CONFIG_LED0_GPIO_PIN           45

#define CONFIG_MOTOR_LEFT_GPIO_PIN     19
#define CONFIG_MOTOR_RIGHT_GPIO_PIN    23

#define CONFIG_GPIO_OUTPUT_PA_PIN      51

#define CONFIG_I2C_NUM                 I2C_NUM_0
#define CONFIG_I2C0_SCL_PIN            7
#define CONFIG_I2C0_SDA_PIN            6

#define CONFIG_I2S_NUM                 I2S_NUM_0
#define CONFIG_I2S0_MCK_PIN            8
#define CONFIG_I2S0_SCK_PIN            9
#define CONFIG_I2S0_WS_PIN             11
#define CONFIG_I2S0_DO_PIN             12
#define CONFIG_I2S0_DI_PIN             10

#define CONFIG_CAN0_TX_PIN             41
#define CONFIG_CAN0_RX_PIN             42

#define CONFIG_IMU_UART_NUM            UART_NUM_1
#define CONFIG_IMU_UART_TX_PIN         14
#define CONFIG_IMU_UART_RX_PIN         15

#define CONFIG_BATTERY_VOL_ADC_NUM     ADC_UNIT_2
#define CONFIG_BATTERY_VOL_ADC_CHANNEL ADC_CHANNEL_0
#define CONFIG_BATTERY_VOLTAGE_ADC_PIN 49

#define CONFIG_C6_UART_NUM UART_NUM_2
#define CONFIG_C6_UART_TX_PIN 43
#define CONFIG_C6_UART_RX_PIN 44


#endif



#define LEFT_MOTOR_CAN_ID 0x01
#define RIGHT_MOTOR_CAN_ID 0x02
#define BATTERY_CAN_ID 0xF4
#define MCU_CAN_ID 0xFD

    // 喇叭状态
    enum
    {
        SPEAKER_MUTE = 0,           // 0：无需播放
        SPEAKER_POWERON,            // 1：开机提示音
        SPEAKER_START,              // 2：启动提示音
        SPEAKER_CLOSE,              // 3：关闭提示音
        SPEAKER_ASSIST,             // 4：助力模式提示音
        SPEAKER_FIT,                // 5：健身模式提示音
        SPEAKER_WIFI_CONNECTED,     // 6：WIFI连接成功
        SPEAKER_HOST_CONNECTED,     // 7：上位机连接成功
        SPEAKER_ASSIST_ON,          // 开始助力
        SPEAKER_ASSIST_OFF,         // 停止助力
        SPEAKER_LEG_STAG_RELEASED,  // 腿带松开
        SPEAKER_LEG_STAG_TIGHTENED, // 腿带已绑紧
        SPEAKER_WALK_SPEED_SLOW,    // 慢速走
        SPEAKER_WALK_SPEED_NORMAL,  // 中速走
        SPEAKER_WALK_SPEED_QUICK,
        SPEAKER_ASSIST_BOOST,                // 助力增强
        SPEAKER_ASSIST_LEVEL,                // 助力挡位调节
        SPEAKER_LIGHT_ASSIST_1,              // 轻柔 助力挡位1
        SPEAKER_COMFORT_ASSIST_2,            // 舒适 助力挡位2
        SPEAKER_BALANCE_ASSIST_3,            // 均衡 助力挡位3
        SPEAKER_BOOST_ASSIST_4,              // 增强 助力挡位4
        SPEAKER_TURBO_ASSIST_5,              // 强力 助力挡位5
        SPEAKER_STAND_UPRIGHT_BEFORE_ENABLE, // 请站直后开启助力
        SPEAKER_STANDARD_ASSIST,
        SPEAKER_CUSTOM_ASSIST,
        SPEAKER_INTELLIGENT_ASSIST,
    };

/************ 通信相关 ************/

/*********************************/
#define FRAME_HEADER_NUM 2
#define FRAME_FOOTER_NUM 1
#define TIMESTAMP_NUM 3

#define NUM_DATA 17
#define NUM_DEBUG_DATA 32
#define DATA_LEN (NUM_DATA * 2 + FRAME_HEADER_NUM + FRAME_FOOTER_NUM + TIMESTAMP_NUM + 1 + 1 + 2)
#define DEBUG_DATA_LEN (NUM_DEBUG_DATA * 2 + FRAME_HEADER_NUM + FRAME_FOOTER_NUM + TIMESTAMP_NUM)
#define RECV_DATA_LEN 21

    // 数据包结构体
    typedef struct
    {
        float acc[3];  // 三轴加速度
        float gyro[3]; // 三轴角速度
        float height;  // 高度
        float q[4];    // 四元数

        float hip_pos[2];
        float hip_speed[2];
        float hip_speed_filter[2];
        float hip_torque[2];

        float target_torque; // 控制器规划出的目标力矩（步态）

        uint8_t gait_pred;    // 步态预测
        uint8_t terrain_pred; // 地形预测
    } sensor_data_t;

    typedef struct
    {
        float data_channel[NUM_DEBUG_DATA]; // 20个数据通道
    } debug_data_t;

    extern sensor_data_t exo_sensor_data;
    extern debug_data_t tcp_debug_data;
    extern uint8_t motor_fb_update[2]; // 收到电机反馈帧

// 定义滑窗大小
#define CONTROL_TS 2 // 2ms = 500Hz
#define JOINT_NUM 2
#define LEFT_HIP_JOINT 1
#define RIGHT_HIP_JOINT 0

#define JOINT_SPEED_WINDOW_SIZE 150

#define IMU_HEIGHT_WINDOW_SIZE 100
    extern float joint_speed_avg[JOINT_NUM];

#define JOINT_POSITION_WINDOW_SIZE 10
    extern float joint_position_avg[2];

#define GAIT_CYCLE_WINDOW_SIZE 10

#ifdef __cplusplus
}
#endif

#endif
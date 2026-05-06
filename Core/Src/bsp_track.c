#include "bsp_track.h"

// 兼容宏定义：如果你在 CubeMX 里设了 User Label (比如 TRACK_CH1)，就用你的；
// 如果没设，这里提供默认的物理引脚映射，保证代码绝对不报错。
#ifndef TRACK_CH1_Pin
    #define TRACK_CH1_Pin GPIO_PIN_11
    #define TRACK_CH1_GPIO_Port GPIOF
    #define TRACK_CH2_Pin GPIO_PIN_13
    #define TRACK_CH2_GPIO_Port GPIOF
    #define TRACK_CH3_Pin GPIO_PIN_15
    #define TRACK_CH3_GPIO_Port GPIOF
    #define TRACK_CH4_Pin GPIO_PIN_1
    #define TRACK_CH4_GPIO_Port GPIOG
    #define TRACK_CH5_Pin GPIO_PIN_8
    #define TRACK_CH5_GPIO_Port GPIOE
    #define TRACK_CH6_Pin GPIO_PIN_10
    #define TRACK_CH6_GPIO_Port GPIOE
    #define TRACK_CH7_Pin GPIO_PIN_12
    #define TRACK_CH7_GPIO_Port GPIOE
    #define TRACK_CH8_Pin GPIO_PIN_14
    #define TRACK_CH8_GPIO_Port GPIOE
#endif

// 初始化 (保留结构完整性，CubeMX的 MX_GPIO_Init 已经做过了)
void BSP_Track_Init(void) {
    // 留空即可
}

// 读取 8 路灰度传感器的状态
void BSP_Track_Read(Track_Data_t *track_data) {
    // LM393模块通常：遇到黑线输出1，遇到白底输出0 (或者是反过来的，需要在实车上测试一次)
    // 这里直接读取引脚电平
    track_data->ch1 = HAL_GPIO_ReadPin(TRACK_CH1_GPIO_Port, TRACK_CH1_Pin);
    track_data->ch2 = HAL_GPIO_ReadPin(TRACK_CH2_GPIO_Port, TRACK_CH2_Pin);
    track_data->ch3 = HAL_GPIO_ReadPin(TRACK_CH3_GPIO_Port, TRACK_CH3_Pin);
    track_data->ch4 = HAL_GPIO_ReadPin(TRACK_CH4_GPIO_Port, TRACK_CH4_Pin);
    track_data->ch5 = HAL_GPIO_ReadPin(TRACK_CH5_GPIO_Port, TRACK_CH5_Pin);
    track_data->ch6 = HAL_GPIO_ReadPin(TRACK_CH6_GPIO_Port, TRACK_CH6_Pin);
    track_data->ch7 = HAL_GPIO_ReadPin(TRACK_CH7_GPIO_Port, TRACK_CH7_Pin);
    track_data->ch8 = HAL_GPIO_ReadPin(TRACK_CH8_GPIO_Port, TRACK_CH8_Pin);
}

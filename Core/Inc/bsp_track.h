#ifndef __BSP_TRACK_H
#define __BSP_TRACK_H

#include "main.h"

// 8路灰度传感器数据结构体
typedef struct {
    uint8_t ch1;  // 最左侧 (PF11)
    uint8_t ch2;  // 左侧   (PF13)
    uint8_t ch3;  // 左侧   (PF15)
    uint8_t ch4;  // 中心左 (PG1)
    uint8_t ch5;  // 中心右 (PE8)
    uint8_t ch6;  // 右侧   (PE10)
    uint8_t ch7;  // 右侧   (PE12)
    uint8_t ch8;  // 最右侧 (PE14)
} Track_Data_t;

// 函数声明
void BSP_Track_Init(void);
void BSP_Track_Read(Track_Data_t *track_data);

#endif

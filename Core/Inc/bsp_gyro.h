#ifndef __BSP_GYRO_H
#define __BSP_GYRO_H

#include "main.h"
#include <stdint.h>

// 只保留中断方案的全局变量声明
extern uint8_t Gyro_RxByte;
extern float Raw_Yaw;       // 把static改成extern，Debug可见
extern float Software_Offset;

// 只保留中断方案的函数声明
void BSP_Gyro_Init(void);
void Gyro_Set_Zero(void);
float Gyro_Get_Angle(void);
void Gyro_Process_RxByte(uint8_t data);

// 删除所有DMA相关声明
// void Gyro_Parse_DMA_Buf(void);
// void Gyro_Receive_Frame(void);
// extern uint32_t Gyro_Rx_Count;
// extern uint8_t DMA_Rx_Buf[128];
// extern uint8_t FrameBuffer[11];

#endif

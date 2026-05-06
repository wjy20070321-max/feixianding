#ifndef __BSP_SERVO_H
#define __BSP_SERVO_H

#include "main.h"

// 定义舵机ID
#define SERVO_LIFT  1  // 升降 (270度) -> TIM10
#define SERVO_HORI  2  // 水平 (270度) -> TIM11
#define SERVO_DISC  3  // 转盘 (360度) -> TIM12

// 初始化
void BSP_Servo_Init(void);

/**
 * @brief 设置舵机角度
 * @param servo_id: 舵机ID
 * @param angle: 目标角度 (0 ~ 270 或 0 ~ 360)
 */
void Servo_Set_Angle(uint8_t servo_id, float angle);

#endif

// bsp_motor.h - BSP电机驱动头文件（仅包含应用层接口）
#ifndef __BSP_MOTOR_H__
#define __BSP_MOTOR_H__

#include "main.h"
#include "main_controller.h"  // 包含主控制器接口
#include "common_types.h"     // 包含统一类型定义

// 电机控制接口
void BSP_Motor_Init(void);
void BSP_Motor_Set_Speed(uint8_t motor_id, int32_t speed);
void BSP_Motor_Stop(uint8_t motor_id);
void BSP_Motor_Stop_All(void);

// 麦轮运动控制接口
void BSP_Mecanum_Move(float vx, float vy, float vw);
void BSP_Mecanum_Stop(void);
void BSP_Mecanum_Move_Forward(float speed);
void BSP_Mecanum_Move_Backward(float speed);
void BSP_Mecanum_Move_Left(float speed);
void BSP_Mecanum_Move_Right(float speed);
void BSP_Mecanum_Rotate_Left(float speed);
void BSP_Mecanum_Rotate_Right(float speed);

// 高级运动控制接口
void BSP_Move_To_Position(float x, float y, float angle);
void BSP_Move_OpenLoop(float distance, float speed);
void BSP_Stop(void);

#endif

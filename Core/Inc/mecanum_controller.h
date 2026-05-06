// mecanum_controller.h
#ifndef __MECANUM_CONTROLLER_H__
#define __MECANUM_CONTROLLER_H__

#include "main.h"
#include "pwm_controller.h"  // 包含PWM控制器和电机ID定义

// 麦轮运动控制接口
void Mecanum_Controller_Init(void);
void Mecanum_Controller_Move(float vx, float vy, float vw);
void Mecanum_Controller_Stop(void);
void Mecanum_Controller_Move_Forward(float speed);
void Mecanum_Controller_Move_Backward(float speed);
void Mecanum_Controller_Move_Left(float speed);
void Mecanum_Controller_Move_Right(float speed);
void Mecanum_Controller_Rotate_Left(float speed);
void Mecanum_Controller_Rotate_Right(float speed);

#endif

// pwm_controller.h
#ifndef __PWM_CONTROLLER_H__
#define __PWM_CONTROLLER_H__

#include "main.h"
#include "motor_hal.h"  // 包含电机ID定义

// PWM电机控制接口
void PWM_Controller_Init(void);
void PWM_Controller_Set_Speed(uint8_t motor_id, int32_t speed);
void PWM_Controller_Stop(uint8_t motor_id);
void PWM_Controller_Stop_All(void);

#endif

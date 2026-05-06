// motor_hal.h
#ifndef __MOTOR_HAL_H__
#define __MOTOR_HAL_H__

#include "main.h"
#include "common_types.h"

// 外部定时器句柄 (请确保main.c或tim.c中已定义)
extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim4;

// --- 硬件抽象接口 ---
void HAL_Motor_Init(void);
void HAL_Motor_SetDir(uint8_t motor_id, uint8_t dir);
void HAL_Motor_TogglePulse(uint8_t motor_id); // 翻转脉冲脚
void HAL_Motor_SetTimerFreq(uint8_t motor_id, uint32_t freq_hz);
void HAL_Motor_StartTimer(uint8_t motor_id);
void HAL_Motor_StopTimer(uint8_t motor_id);

#endif

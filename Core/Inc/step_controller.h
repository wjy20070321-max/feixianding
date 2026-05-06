// step_controller.h
#ifndef __STEP_CONTROLLER_H__
#define __STEP_CONTROLLER_H__

#include "main.h"

// 步进电机状态
typedef enum {
    STEP_STATE_STOP = 0,
    STEP_STATE_ACCEL,
    STEP_STATE_RUN,
    STEP_STATE_DECEL,
    STEP_STATE_INFINITE // 新增：无限运行模式(用于速度控制)
} StepState_t;

// 控制数据
typedef struct {
    StepState_t state;
    uint8_t direction;
    int32_t current_pos;
    
    // 运动参数
    uint32_t total_steps;
    uint32_t steps_counter;
    
    // 速度/加减速参数
    uint32_t current_delay; // 当前ARR值
    uint32_t min_delay;     // 目标速度对应的ARR
    uint32_t accel_delta;   // 每次中断改变的ARR值
    uint32_t ramp_steps;    // 加速段步数
    
} StepControlData_t;

void Step_Controller_Init(void);
// 位置模式：走指定步数
void Step_Controller_Move(uint8_t id, int32_t steps, uint32_t speed, uint32_t accel);
// 速度模式：一直走
void Step_Controller_Run(uint8_t id, int32_t speed);
void Step_Controller_Stop(uint8_t id);
// 中断处理 (放入 stm32f4xx_it.c)
void Step_Controller_ISR_Handler(TIM_HandleTypeDef *htim);

#endif

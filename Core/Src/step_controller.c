// step_controller.c
#include "step_controller.h"
#include "motor_hal.h"
#include <stdlib.h>

static StepControlData_t step_data[5]; // 1-4有效

void Step_Controller_Init(void) {
    HAL_Motor_Init();
    for(int i=1; i<=4; i++) {
        step_data[i].state = STEP_STATE_STOP;
    }
}

// 速度模式：用于麦轮连续运动
void Step_Controller_Run(uint8_t id, int32_t speed) {
    if(id < 1 || id > 4) return;
    
    StepControlData_t *p = &step_data[id];
    
    if (speed == 0) {
        Step_Controller_Stop(id);
        return;
    }

    // 设置方向
    uint8_t dir = (speed > 0) ? 1 : 0;
    HAL_Motor_SetDir(id, dir);
    p->direction = dir;

    // 设置速度 (直接设定频率)
    uint32_t abs_speed = abs(speed);
    // 限制一下最大最小频率
    if(abs_speed > 20000) abs_speed = 20000; 
    
    HAL_Motor_SetTimerFreq(id, abs_speed);
    
    p->state = STEP_STATE_INFINITE; // 设为无限模式
    HAL_Motor_StartTimer(id);
}

// 位置模式：带加减速
void Step_Controller_Move(uint8_t id, int32_t steps, uint32_t speed, uint32_t accel) {
    if(id < 1 || id > 4) return;
    StepControlData_t *p = &step_data[id];
    
    // 1. 停止旧运动
    HAL_Motor_StopTimer(id);
    
    // 2. 设置参数
    p->direction = (steps > 0) ? 1 : 0;
    HAL_Motor_SetDir(id, p->direction);
    p->total_steps = abs(steps);
    p->steps_counter = 0;
    
    // 3. 计算梯形参数
    if(speed == 0) speed = 1000;
    p->min_delay = 1000000 / speed; // 目标ARR
    p->current_delay = p->min_delay * 5; // 启动ARR (较慢)
    p->ramp_steps = p->total_steps / 4; // 简单设定加速段
    if(p->ramp_steps > 1000) p->ramp_steps = 1000;
    
    p->accel_delta = (p->current_delay - p->min_delay) / p->ramp_steps;
    if(p->accel_delta == 0) p->accel_delta = 1;

    p->state = STEP_STATE_ACCEL;
    
    // 4. 启动
    HAL_Motor_SetTimerFreq(id, 1000000 / p->current_delay);
    HAL_Motor_StartTimer(id);
}

void Step_Controller_Stop(uint8_t id) {
    HAL_Motor_StopTimer(id);
    step_data[id].state = STEP_STATE_STOP;
}

// 核心中断逻辑
void Step_Controller_ISR_Handler(TIM_HandleTypeDef *htim) {
    uint8_t id = 0;
    // 匹配定时器句柄
    if(htim->Instance == TIM4) id = 1;
    else if(htim->Instance == TIM1) id = 2;
    else if(htim->Instance == TIM8) id = 3;
    else if(htim->Instance == TIM3) id = 4;
    
    if(id == 0) return;
    StepControlData_t *p = &step_data[id];

    // 1. 产生脉冲
    HAL_Motor_TogglePulse(id); // 这里只翻转一次，频率=中断频率/2? 
    // 不，通常步进驱动器需要一个完整的High-Low脉冲。
    // 为了简化，我们可以在这里直接操作：拉高->微延时->拉低
    // 或者利用 Toggle，但ARR需要减半。
    // 最好是：在 motor_hal 中，PUL_TOGGLE 改为 PUL_HIGH; delay; PUL_LOW
    // 这里我们假设 toggle 模式下，中断频率是脉冲频率的2倍。
    // 为了代码简单，我们假设驱动器只在上升沿动作，所以这里 toggle 两次算一步？
    // 不，为了最快响应，建议 HAL_Motor_TogglePulse 改成 发送一个完整脉冲。
    // 修正：HAL_Motor_TogglePulse 里写: Pin_Set; asm("nop"); Pin_Reset;
    
    // 2. 计数与状态管理
    p->steps_counter++;
    if(p->direction) p->current_pos++; else p->current_pos--;

    // 3. 模式处理
    if (p->state == STEP_STATE_INFINITE) {
        // 无限模式：不计数停止，只发脉冲
        return;
    }

    // 4. 位置模式：加减速与停止
    if (p->steps_counter >= p->total_steps) {
        Step_Controller_Stop(id);
        return;
    }
    
    // 动态调整ARR (S/梯形曲线)
    if (p->state == STEP_STATE_ACCEL) {
        if (p->steps_counter >= p->ramp_steps) {
            p->state = STEP_STATE_RUN;
            p->current_delay = p->min_delay;
        } else {
            if (p->current_delay > p->min_delay) p->current_delay -= p->accel_delta;
        }
        __HAL_TIM_SET_AUTORELOAD(htim, p->current_delay);
    }
    else if (p->state == STEP_STATE_RUN) {
        if (p->total_steps - p->steps_counter <= p->ramp_steps) {
            p->state = STEP_STATE_DECEL;
        }
    }
    else if (p->state == STEP_STATE_DECEL) {
        p->current_delay += p->accel_delta;
        __HAL_TIM_SET_AUTORELOAD(htim, p->current_delay);
    }
}

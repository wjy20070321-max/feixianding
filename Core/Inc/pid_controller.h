// pid_controller.h - 修复后的版本
#ifndef __PID_CONTROLLER_H__
#define __PID_CONTROLLER_H__

#include "main.h"

// PID控制器结构
typedef struct {
    float Kp, Ki, Kd;
    float prev_error;
    float integral;
    float output_limit;
    float min_output;
} PIDController_t;

// PID控制接口
void PID_Init(PIDController_t *pid, float kp, float ki, float kd, float limit);
float PID_Calculate(PIDController_t *pid, float error);
void PID_Reset(PIDController_t *pid);

#endif

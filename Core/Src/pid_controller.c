// pid_controller.c
#include "pid_controller.h"
#include <math.h>

void PID_Init(PIDController_t *pid, float kp, float ki, float kd, float limit) {
    pid->Kp = kp;
    pid->Ki = ki;
    pid->Kd = kd;
    pid->prev_error = 0;
    pid->integral = 0;
    pid->output_limit = limit;
    pid->min_output = -limit;
}

float PID_Calculate(PIDController_t *pid, float error) {
    pid->integral += error;
    
    // 积分限幅
    if(pid->integral > 200) pid->integral = 200;
    if(pid->integral < -200) pid->integral = -200;
    
    float derivative = error - pid->prev_error;
    float output = (pid->Kp * error) + (pid->Ki * pid->integral) + (pid->Kd * derivative);
    pid->prev_error = error;
    
    // 输出限幅
    if(output > pid->output_limit) output = pid->output_limit;
    if(output < pid->min_output) output = pid->min_output;
    
    return output;
}

void PID_Reset(PIDController_t *pid) {
    pid->prev_error = 0;
    pid->integral = 0;
}

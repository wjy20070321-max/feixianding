// pwm_controller.c
#include "pwm_controller.h"

void PWM_Controller_Init(void) {
    HAL_Motor_Init();
}

void PWM_Controller_Set_Speed(uint8_t motor_id, int32_t speed) {
    HAL_Motor_Set_PWM_Speed(motor_id, speed);
}

void PWM_Controller_Stop(uint8_t motor_id) {
    HAL_Motor_Set_PWM_Speed(motor_id, 0);
}

void PWM_Controller_Stop_All(void) {
    for(int i = 1; i <= 4; i++) {
        HAL_Motor_Set_PWM_Speed(i, 0);
    }
}

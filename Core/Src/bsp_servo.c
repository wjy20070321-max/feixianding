#include "bsp_servo.h"
#include "tim.h"

// 宏定义
#define LIFT_TIM    &htim10
#define HORI_TIM    &htim11
#define DISC_TIM    &htim12
#define SERVO_CH    TIM_CHANNEL_1 // 都是通道1

void BSP_Servo_Init(void) {
    HAL_TIM_PWM_Start(LIFT_TIM, SERVO_CH);
    HAL_TIM_PWM_Start(HORI_TIM, SERVO_CH);
    HAL_TIM_PWM_Start(DISC_TIM, SERVO_CH);
}

void Servo_Set_Angle(uint8_t servo_id, float angle) {
    TIM_HandleTypeDef* tim;
    float max_angle;
    
    // 1. 选择参数
    switch(servo_id) {
        case SERVO_LIFT: 
            tim = LIFT_TIM; 
            max_angle = 270.0f; // 升降是270度
            break;
        case SERVO_HORI: 
            tim = HORI_TIM; 
            max_angle = 270.0f; // 水平是270度
            break;
        case SERVO_DISC: 
            tim = DISC_TIM; 
            max_angle = 360.0f; // 转盘是360度
            break;
        default: return;
    }
    
    // 2. 限制范围
    if(angle < 0) angle = 0;
    if(angle > max_angle) angle = max_angle;
    
    // 3. 计算脉宽 (CCR)
    // 0度 = 0.5ms = 500us
    // Max度 = 2.5ms = 2500us
    // 公式: CCR = 500 + (angle / max_angle) * 2000
    uint32_t ccr = 500 + (uint32_t)((angle / max_angle) * 2000.0f);
    
    // 4. 设置寄存器
    __HAL_TIM_SET_COMPARE(tim, SERVO_CH, ccr);
}

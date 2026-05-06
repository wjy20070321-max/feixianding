#include "mecanum_controller.h"
#include "step_controller.h" // 直接引用步进控制，不再引用 pwm_controller
#include "common_types.h"
#include <math.h>

// 脉冲换算系数 (需要根据你的轮子和细分修改)
// 假设：轮子直径75mm，16细分(3200脉冲/圈)
// 1m/s = 1000mm/s
// 转速(r/s) = 1000 / (PI * 75) ≈ 4.24 r/s
// 脉冲频率 = 4.24 * 3200 ≈ 13580 Hz
// 系数 = 13.58
#define PULSE_RATIO  13.58f  

void Mecanum_Controller_Init(void) {
    Step_Controller_Init();
}

void Mecanum_Controller_Move(float vx, float vy, float vw) {
    // ---------------------------------------------------------
    // O型麦克纳姆轮 解算公式 (O-Shape Configuration)
    // + 左侧电机硬件镜像极性补偿
    // ---------------------------------------------------------
    
    // 临时变量
    float V_y = vy;  // 前进后退
    float V_x = vx;  // 左右平移
    float V_w = vw;  // 原地旋转 

    // 1. O型典型公式：算出车轮真实的物理期望转动方向
    // 正数代表期望车轮【向前滚动】，负数代表期望车轮【向后滚动】
    float v_lf_phys = V_y - V_x + V_w; // 左前期望
    float v_rf_phys = V_y + V_x - V_w; // 右前期望
    float v_lb_phys = V_y + V_x + V_w; // 左后期望
    float v_rb_phys = V_y - V_x - V_w; // 右后期望

    // 2. 【核心修复】：由于你的左侧两个电机物理接线与右侧是镜像反向的，
    // 单片机给正向脉冲时，左边会倒退。
    // 因此，我们强行给左边两个电机的结算结果加上负号（-），负负得正，完美纠正！
    float v1 = -v_lf_phys;  // 左前 LF (加负号反转极性)
    float v2 =  v_rf_phys;  // 右前 RF (正常)
    float v3 = -v_lb_phys;  // 左后 LB (加负号反转极性)
    float v4 =  v_rb_phys;  // 右后 RB (正常)

    // --- 转换为脉冲频率 ---
    int32_t s1 = (int32_t)(v1 * PULSE_RATIO);
    int32_t s2 = (int32_t)(v2 * PULSE_RATIO);
    int32_t s3 = (int32_t)(v3 * PULSE_RATIO);
    int32_t s4 = (int32_t)(v4 * PULSE_RATIO);

    // --- 发送到底层 ---
    // 确保你的电机ID (MOTOR_LF等) 和物理接线是对应的！
    Step_Controller_Run(MOTOR_LF, s1);
    Step_Controller_Run(MOTOR_RF, s2);
    Step_Controller_Run(MOTOR_LB, s3);
    Step_Controller_Run(MOTOR_RB, s4);
}

void Mecanum_Controller_Stop(void) {
    Step_Controller_Stop(1);
    Step_Controller_Stop(2);
    Step_Controller_Stop(3);
    Step_Controller_Stop(4);
}

// --- 保持接口兼容性 ---
void Mecanum_Controller_Move_Forward(float speed)  { Mecanum_Controller_Move(0, speed, 0); }
void Mecanum_Controller_Move_Backward(float speed) { Mecanum_Controller_Move(0, -speed, 0); }
void Mecanum_Controller_Move_Left(float speed)     { Mecanum_Controller_Move(-speed, 0, 0); }
void Mecanum_Controller_Move_Right(float speed)    { Mecanum_Controller_Move(speed, 0, 0); }
void Mecanum_Controller_Rotate_Left(float speed)   { Mecanum_Controller_Move(0, 0, speed); }
void Mecanum_Controller_Rotate_Right(float speed)  { Mecanum_Controller_Move(0, 0, -speed); }

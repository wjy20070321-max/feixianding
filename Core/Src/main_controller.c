// main_controller.c
#include "main_controller.h"
#include "cmsis_os.h"
#include <math.h>

// 机器人参数
#define WHEEL_TRACK_MM 155.0f
#define WHEEL_BASE_MM 201.0f

// 全局变量
static float current_x = 0, current_y = 0, current_angle = 0;
static float target_x = 0, target_y = 0, target_angle = 0;
static ControlMode_t control_mode = CTRL_MODE_IDLE;

// PID控制器实例
static PIDController_t pid_x, pid_y, pid_w;

void Main_Controller_Init(void) {
    Mecanum_Controller_Init();
    
    // 初始化PID控制器
    PID_Init(&pid_x, 2.5f, 0.0f, 0.0f, 800.0f);
    PID_Init(&pid_y, 2.5f, 0.0f, 0.0f, 800.0f);
    PID_Init(&pid_w, 5.0f, 0.0f, 0.0f, 200.0f);
    
    control_mode = CTRL_MODE_IDLE;
}

void Main_Controller_Move_OpenLoop(float distance, float speed) {
    if(distance == 0) return;
    if(speed <= 0) speed = 100;
    
    // 计算运行时间（毫秒）
    uint32_t time_ms = (uint32_t)(fabs(distance) * 1000.0f / speed);
    
    // 设置运动方向
    float move_speed = (distance > 0) ? speed : -speed;
    
    control_mode = CTRL_MODE_OPEN_LOOP;
    
    // 直行运动
    Mecanum_Controller_Move(0, move_speed, 0);
    
    // 停止
    Main_Controller_Stop();
}

void Main_Controller_Move_To_Position(float x, float y, float angle) {
    target_x = x;
    target_y = y;
    target_angle = angle;
    
    // 重置PID积分
    PID_Reset(&pid_x);
    PID_Reset(&pid_y);
    PID_Reset(&pid_w);
    
    control_mode = CTRL_MODE_POSITION_PID;
}

void Main_Controller_Stop(void) {
    control_mode = CTRL_MODE_IDLE;
    Mecanum_Controller_Stop();
}

void Main_Controller_Adjust_Position(float dx, float dy) {
    // 获取当前角度（弧度）
    float rad = current_angle * (3.1415926f / 180.0f);
    
    // 坐标变换：车身坐标系 -> 世界坐标系
    float d_world_x = dx * cos(rad) - dy * sin(rad);
    float d_world_y = dx * sin(rad) + dy * cos(rad);

    // 更新目标点
    target_x = current_x + d_world_x;
    target_y = current_y + d_world_y;
    
    control_mode = CTRL_MODE_POSITION_PID;
}

uint8_t Main_Controller_Is_Arrived(void) {
    return (control_mode == CTRL_MODE_IDLE) ? 1 : 0;
}

void Main_Controller_Task(void) {
    while(1) {
        switch(control_mode) {
            case CTRL_MODE_IDLE:
                Mecanum_Controller_Stop();
                break;
                
            case CTRL_MODE_OPEN_LOOP:
                // 开环模式下，运动已在Move_OpenLoop中处理
                break;
                
            case CTRL_MODE_POSITION_PID:
            {
                // 计算误差
                float err_x = target_x - current_x;
                float err_y = target_y - current_y;
                float err_w = target_angle - current_angle;
                
                // 角度误差归一化到[-180, 180]
                while(err_w > 180.0f) err_w -= 360.0f;
                while(err_w < -180.0f) err_w += 360.0f;
                
                // PID计算
                float v_world_x = PID_Calculate(&pid_x, err_x);
                float v_world_y = PID_Calculate(&pid_y, err_y);
                float v_turn = PID_Calculate(&pid_w, err_w);
                
                // 更新位置估计
                current_x += v_world_x * 0.01f;  // 假设10ms控制周期
                current_y += v_world_y * 0.01f;
                
                // 检查是否到达目标
                if(fabs(err_x) < 5.0f && fabs(err_y) < 5.0f && fabs(err_w) < 2.0f) {
                    control_mode = CTRL_MODE_IDLE;
                    Mecanum_Controller_Stop();
                } else {
                    // 坐标变换：世界坐标系 -> 车身坐标系
                    float rad = current_angle * (3.1415926f / 180.0f);
                    float v_robot_x = v_world_x * cos(rad) + v_world_y * sin(rad);
                    float v_robot_y = -v_world_x * sin(rad) + v_world_y * cos(rad);
                    
                    // 执行运动
                    Mecanum_Controller_Move(v_robot_x, v_robot_y, v_turn);
                }
                break;
            }
                
            default:
                control_mode = CTRL_MODE_IDLE;
                Mecanum_Controller_Stop();
                break;
        }
        
        osDelay(10);  // 100Hz控制频率
    }
}

#include "app_track.h"
#include "bsp_track.h"
#include "mecanum_controller.h" 

// ?? 重要配置：根据你的实车情况修改
// 如果你的模块压到黑线灯灭、输出 1，则设为 1
// 如果压到黑线灯亮、输出 0，则设为 0
#define SENSOR_ON_LINE  1  

// 定义一个全局控制对象，方便调参
Track_Ctrl_t TrackCtrl = {
    .error = 0.0f,
    .last_error = 0.0f,
    .base_speed = 800, // 默认巡航速度 (根据你的小车量级修改)
    .kp = 80.0f,       // 转向比例 (极其重要，需要微调)	 50		80
    .kd = 18.0f        // 转向微分 (防止车头左右摇摆晃动) 15		18
};

void App_Track_Init(void) {
    BSP_Track_Init();
}

// 核心计算：获取当前偏离中心线的误差值
float App_Track_Get_Error(void) {
    Track_Data_t t;
    BSP_Track_Read(&t);

    // 统一逻辑：让 t.chX 为 1 时代表“压到了线”
    #if SENSOR_ON_LINE == 0
        t.ch1 = !t.ch1; t.ch2 = !t.ch2; t.ch3 = !t.ch3; t.ch4 = !t.ch4;
        t.ch5 = !t.ch5; t.ch6 = !t.ch6; t.ch7 = !t.ch7; t.ch8 = !t.ch8;
    #endif

    // 计算压到线的探头总数
    int sum = t.ch1 + t.ch2 + t.ch3 + t.ch4 + t.ch5 + t.ch6 + t.ch7 + t.ch8;

    // --- 脱线保护机制 ---
    if (sum == 0) {
        // 如果全没压到线（比如冲出赛道了）
        // 根据最后一次的误差，判断该往哪边“猛打方向盘”找回黑线
        if (TrackCtrl.last_error > 0) return 5.0f;  // 狠狠往右找
        if (TrackCtrl.last_error < 0) return -5.0f; // 狠狠往左找
        return 0.0f; // 原地不动
    }

    // --- 加权平均法计算偏差 ---
    // 探头分布： 1   2   3   4 || 5   6   7   8
    // 权重分配：-4  -3  -2  -1 || 1   2   3   4
    float weighted_sum = t.ch1 * (-4.0f) + t.ch2 * (-3.0f) + 
                         t.ch3 * (-2.0f) + t.ch4 * (-1.0f) +
                         t.ch5 * ( 1.0f) + t.ch6 * ( 2.0f) + 
                         t.ch7 * ( 3.0f) + t.ch8 * ( 4.0f);

    TrackCtrl.error = weighted_sum / (float)sum;
    TrackCtrl.last_error = TrackCtrl.error; // 记住这次的误差

    return TrackCtrl.error;
}

// 执行循迹动作：自动计算偏差并控制底盘走线
void App_Track_Follow_Line(int base_speed) {
    float current_error = App_Track_Get_Error();
    
    // --- PD 控制器计算旋转速度 ---
    // P(比例): 偏差越大，转得越猛
    // D(微分): 偏差变化越快，给予一个阻尼，防止“画龙”
    float delta_error = current_error - TrackCtrl.last_error;
    float turn_adjust = (current_error * TrackCtrl.kp) + (delta_error * TrackCtrl.kd);
    
    // 限制最大旋转速度，防止车漂移
    if(turn_adjust >  1500) turn_adjust =  1500;
    if(turn_adjust < -1500) turn_adjust = -1500;

    // --- 控制底盘 ---
    // 假设 Mecanum_Controller_Move(vx, vy, vw)
    // vx 是前进速度，vy 是横移速度(循迹一般不用设为0)，vw 是自转速  度
    // 注意：如果发现车往反方向转，把 turn_adjust 前面加个负号：-turn_adjust
    Mecanum_Controller_Move(0, base_speed, (int)turn_adjust);
}

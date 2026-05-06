// app_motion.c - 融合【方案一：模糊PID】的版本
#include "app_motion.h"
#include "bsp_motor.h"
#include <math.h>
#include "cmsis_os.h"
#include "bsp_gyro.h" 
#include <stdlib.h>
#include "mecanum_controller.h" // 使用你之前验证能转的驱动

// 1. 引入模糊PID黑盒
#include "fuzzy_pid.h" 

// 加上 volatile，警告编译器绝对不许优化这个变量！
volatile float debug_show_angle = 0.0f;

// ==========================================
//   1. 机器人参数
// ==========================================
#define WHEEL_TRACK      155.0f  
#define WHEEL_BASE       201.0f  
#define WHEEL_RADIUS     38.5f   
#define PI               3.1415926f
#define RAD_TO_DEG       57.2957f
#define DEG_TO_RAD       0.017453f

// 脉冲换算
#define PULSE_PER_ROUND 3200.0f
#define PULSE_RATIO     (PULSE_PER_ROUND / (2.0f * PI * WHEEL_RADIUS)) 

// ==========================================
//   2. 数据结构与全局变量
// ==========================================
typedef struct { float x, y, angle; } Pose_t;

typedef enum {
    MODE_IDLE = 0,    
    MODE_PID,         
    MODE_OPENLOOP     
} MotionMode_e;

// --- 全局变量 ---
static Pose_t Current_Pose = {0, 0, 0};
static Pose_t Target_Pose = {0, 0, 0};
static MotionMode_e Run_Mode = MODE_IDLE;

// 2. 替换为模糊PID的结构体
static FuzzyPID_TypeDef fuzzy_pid_x; 
static FuzzyPID_TypeDef fuzzy_pid_y;
static FuzzyPID_TypeDef fuzzy_pid_w; 

// ==========================================
//   3. 内部辅助函数
// ==========================================

float Get_Gyro_Angle(void) {
    return Gyro_Get_Angle(); 
}

void Mecanum_Apply(float vx, float vy, float vw) {

    Mecanum_Controller_Move(vx, vy, vw);
}

// ==========================================
//   4. 外部接口实现
// ==========================================

// 停车
void Motion_Stop(void) {
    Run_Mode = MODE_IDLE;
    Mecanum_Apply(0, 0, 0); 
}

// 开环盲跑 (阻塞式，为了配合大饼动作序列)
// dist_mm: 距离，正进负退
// speed_mm_s: 速度 (绝对值)
void Motion_Move_OpenLoop(int dist_mm, int speed_mm_s) {
    if (dist_mm == 0) return;
    if (speed_mm_s <= 0) speed_mm_s = 100;
    // 1. 计算时间    
    uint32_t time_ms = (uint32_t)(fabs((float)dist_mm) * 1000.0f / speed_mm_s);
    // 2. 设定方向和速度
    float v_cmd = (dist_mm > 0) ? (float)speed_mm_s : -(float)speed_mm_s;
    // 3. 切换到开环模式
    Run_Mode = MODE_OPENLOOP;
    // 4. 直接给电机指令 (只走X轴)
    Mecanum_Apply(v_cmd, 0, 0); 
    // 5. 【关键】阻塞等待跑完 (这样 Logic 层的下一句代码才会被执行)
    osDelay(time_ms);
    // 6. 跑完停车
    Motion_Stop();
}

uint8_t Motion_Is_Arrived(void) {
    return (Run_Mode == MODE_IDLE) ? 1 : 0;
}

// 视觉微调
// dx, dy 是摄像头看到的"车身坐标系"下的偏差
// 我们需要把它转换成"世界坐标系"下的目标增量
void Motion_Go_To(float x, float y, float target_angle) {
    Target_Pose.x = x;
    Target_Pose.y = y;
    Target_Pose.angle = target_angle; 
    
    // 3. 每次发起新目标时，清空积分和上次误差，防止历史干扰
    fuzzy_pid_x.error_sum = 0; fuzzy_pid_x.error_last = 0;
    fuzzy_pid_y.error_sum = 0; fuzzy_pid_y.error_last = 0;
    fuzzy_pid_w.error_sum = 0; fuzzy_pid_w.error_last = 0;
    
    Run_Mode = MODE_PID;
}

void Motion_Adjust(float dx_body, float dy_body) {
    float rad = Current_Pose.angle * DEG_TO_RAD;
    float d_world_x = dx_body * cos(rad) - dy_body * sin(rad);
    float d_world_y = dx_body * sin(rad) + dy_body * cos(rad);

    Target_Pose.x = Current_Pose.x + d_world_x;
    Target_Pose.y = Current_Pose.y + d_world_y;
    
    Run_Mode = MODE_PID;
}

// ==========================================
// 纯角度闭环 (原地旋转)
// 屏蔽X和Y轴的位置纠正，强制底盘在“当前自以为的坐标”上旋转
// ==========================================
void Motion_Turn_To(float target_angle) {
    // 1. 将目标 X 和 Y 强行锁定为当前的 X 和 Y
    // 这样 X 和 Y 的 PID 计算误差就会是 0，车子就不会乱跑（后退）了
    Target_Pose.x = Current_Pose.x;
    Target_Pose.y = Current_Pose.y;
    
    // 2. 只有角度是我们真正想改变的
    Target_Pose.angle = target_angle; 
    
    // 3. 清空上次的模糊PID积分历史，防止之前的误差积累干扰这次动作
    fuzzy_pid_x.error_sum = 0; fuzzy_pid_x.error_last = 0;
    fuzzy_pid_y.error_sum = 0; fuzzy_pid_y.error_last = 0;
    fuzzy_pid_w.error_sum = 0; fuzzy_pid_w.error_last = 0;
    
    // 4. 开启闭环模式
    Run_Mode = MODE_PID;
}

// ==========================================
//   5. 任务主循环
// ==========================================
void Task_Motion_Entry(void) {
    // --- 4. 任务开始前：初始化模糊PID参数 ---
    // 参数含义：基础Kp, 基础Ki, 基础Kd, 最大输出速度, 最小输出速度
    FuzzyPID_Init(&fuzzy_pid_x, 2.5f, 0.0f, 1.5f, 800.0f, -800.0f);
    FuzzyPID_Init(&fuzzy_pid_y, 2.5f, 0.0f, 1.5f, 800.0f, -800.0f);
    FuzzyPID_Init(&fuzzy_pid_w, 8.0f, 0.0f, 0.5f, 300.0f, -300.0f);
    
    // 设定缩放因子 (Ke: 误差缩小比例; Kkp, Kki, Kkd: 参数补偿力度)
    // 根据你的距离(mm)和角度(degree)，我设定了一套适合麦轮的初值
	//调试的时候先设为0，差不多再改过去
	FuzzyPID_SetScaleFactors(&fuzzy_pid_x, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    FuzzyPID_SetScaleFactors(&fuzzy_pid_y, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    FuzzyPID_SetScaleFactors(&fuzzy_pid_w, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
//    FuzzyPID_SetScaleFactors(&fuzzy_pid_x, 0.05f, 0.05f, 1.0f, 0.0f, 0.5f);
//    FuzzyPID_SetScaleFactors(&fuzzy_pid_y, 0.05f, 0.05f, 1.0f, 0.0f, 0.5f);
//    FuzzyPID_SetScaleFactors(&fuzzy_pid_w, 0.10f, 0.10f, 2.0f, 0.0f, 0.2f);

    while(1) {
		debug_show_angle = Current_Pose.angle;
		
        // --- Step 1: 感知 ---
        Current_Pose.angle = Get_Gyro_Angle(); 
        
        // --- Step 2: 状态机 ---
        if (Run_Mode == MODE_IDLE) {
            Mecanum_Apply(0, 0, 0); 
        }
        else if (Run_Mode == MODE_OPENLOOP) {
            // 维持开环阻塞
        }
//        else if (Run_Mode == MODE_PID) {
//            // --- Step 3: 计算误差 ---
//            float err_x = Target_Pose.x - Current_Pose.x;
//            float err_y = Target_Pose.y - Current_Pose.y;
//            float err_w = Target_Pose.angle - Current_Pose.angle; 
//            
//            // 角度过零处理保持不变
//            if (err_w > 180.0f)  err_w -= 360.0f;
//            if (err_w < -180.0f) err_w += 360.0f;

//            // --- 5. 核心：调用模糊PID黑盒推理 ---
//            // x 和 y 轴直接输入目标值和当前值
//            float v_world_x = FuzzyPID_Compute(&fuzzy_pid_x, Target_Pose.x, Current_Pose.x);
//            float v_world_y = FuzzyPID_Compute(&fuzzy_pid_y, Target_Pose.y, Current_Pose.y);
//            
//            // w 轴技巧：因为 err_w 已经处理过 360 度跨越问题，
//            // 所以我们把 err_w 当作目标值，0.0f 当作当前值传给黑盒
//            float v_turn    = -FuzzyPID_Compute(&fuzzy_pid_w, err_w, 0.0f);
//            
//            // 2. 更新"虚拟"位置 (Dead Reckoning)
//            Current_Pose.x += v_world_x * 0.01f; 
//            Current_Pose.y += v_world_y * 0.01f;
//            
//            // 3. 判断是否到达 (容差 10mm, 2度)
//            if (fabs(err_x) < 5.0f && fabs(err_y) < 5.0f && fabs(err_w) < 2.0f) {
//                Run_Mode = MODE_IDLE; 
//                v_world_x = 0; v_world_y = 0; v_turn = 0;
//            }
//            
//            // 4. 坐标系转换 (世界 -> 车身)
//            float rad = Current_Pose.angle * DEG_TO_RAD;
//            float v_robot_x = v_world_x * cos(rad) + v_world_y * sin(rad);
//            float v_robot_y = -v_world_x * sin(rad) + v_world_y * cos(rad);
//            
//            // 5. 执行
//            Mecanum_Apply(v_robot_x, v_robot_y, v_turn);
//        }

//		else if (Run_Mode == MODE_PID) {
//            
//            // 1. 计算三轴误差
//            float err_x = Target_Pose.x - Current_Pose.x;
//            float err_y = Target_Pose.y - Current_Pose.y;
//            float err_w = Target_Pose.angle - Current_Pose.angle; 
//            
//            // 角度过零处理 (-180 到 180)
//            if (err_w > 180.0f)  err_w -= 360.0f;
//            if (err_w < -180.0f) err_w += 360.0f;

//            // 2. 计算三轴 PID 输出 (世界坐标系下的期望速度)
//            float v_world_x = FuzzyPID_Compute(&fuzzy_pid_x, Target_Pose.x, Current_Pose.x);
//            float v_world_y = FuzzyPID_Compute(&fuzzy_pid_y, Target_Pose.y, Current_Pose.y);
//            float v_turn    = -FuzzyPID_Compute(&fuzzy_pid_w, err_w, 0.0f);

//            Current_Pose.x += v_world_x * 0.01f; 
//            Current_Pose.y += v_world_y * 0.01f;

//            // 3. 旋转速度限幅与死区补偿 
//            // 限制最大旋转速度，防止边走边转时甩尾太狠把平移带偏
//            if (v_turn > 150.0f)  v_turn = 150.0f;
//            if (v_turn < -150.0f) v_turn = -150.0f;
//            
//            // 只要角度误差还比较大，就绝对不给低于电机启动阈值的速度
//            float min_turn_speed = 35.0f; // 依然是这个魔法值，转不动就调大
//            if (fabs(err_w) > 2.0f) {
//                if (v_turn > 0 && v_turn < min_turn_speed) v_turn = min_turn_speed;
//                if (v_turn < 0 && v_turn > -min_turn_speed) v_turn = -min_turn_speed;
//            }

//            // 4. 世界坐标系 -> 车身坐标系 转换
//            float rad = Current_Pose.angle * DEG_TO_RAD;
//            float v_robot_x = v_world_x * cos(rad) + v_world_y * sin(rad);
//            float v_robot_y = -v_world_x * sin(rad) + v_world_y * cos(rad);

//            // 5. 叠加到 X 轴上
//            // 既然它一转圈就爱往前飘，那就在它算出的车身 X 速度上，动态减去一个向后的速度
//            // 这个操作不影响你正常的 X/Y 移动，相当于底层的力矩前馈补偿
//            v_robot_x -= fabs(v_turn) * 0.15f; 

//            // 6. 综合到达判断 (必须 X, Y, W 都到达目标才算结束)
//            if (fabs(err_x) < 5.0f && fabs(err_y) < 5.0f && fabs(err_w) < 2.0f) {
//                Run_Mode = MODE_IDLE; 
//                v_robot_x = 0.0f; 
//                v_robot_y = 0.0f; 
//                v_turn = 0.0f;
//                // 到达后清空积分项，防止下次启动爆冲
//                fuzzy_pid_x.error_sum = 0;
//                fuzzy_pid_y.error_sum = 0;
//                fuzzy_pid_w.error_sum = 0;
//            }

//            // 7. 发送给底层执行
//            Mecanum_Apply(v_robot_x, v_robot_y, v_turn);
//        }
	else if (Run_Mode == MODE_PID) {
            
            // 1. 计算三轴误差
            float err_x = Target_Pose.x - Current_Pose.x;
            float err_y = Target_Pose.y - Current_Pose.y;
            float err_w = Target_Pose.angle - Current_Pose.angle; 
            
            // 角度过零处理 (-180 到 180)
            if (err_w > 180.0f)  err_w -= 360.0f;
            if (err_w < -180.0f) err_w += 360.0f;

            // 2. 计算目标速度 (这时候 PID 算出来的可能是 800 这种猛烈的目标值)
            float target_v_x = FuzzyPID_Compute(&fuzzy_pid_x, Target_Pose.x, Current_Pose.x);
            float target_v_y = FuzzyPID_Compute(&fuzzy_pid_y, Target_Pose.y, Current_Pose.y);
            float target_v_w = -FuzzyPID_Compute(&fuzzy_pid_w, err_w, 0.0f);

            // ==========================================
            // 🔥 核心修复：加入斜坡函数 (平滑加减速)
            // ==========================================
            static float current_v_x = 0.0f;
            static float current_v_y = 0.0f;
            static float current_v_w = 0.0f;
            
            // 最大加速度步进值 (100Hz下，每拍增加的值)。数值越小，起步/刹车越柔和
            const float ACCEL_XY = 15.0f; 
            const float ACCEL_W  = 10.0f; 

            // 平滑 X 轴
            if (target_v_x - current_v_x > ACCEL_XY)       current_v_x += ACCEL_XY;
            else if (target_v_x - current_v_x < -ACCEL_XY) current_v_x -= ACCEL_XY;
            else                                           current_v_x = target_v_x;

            // 平滑 Y 轴
            if (target_v_y - current_v_y > ACCEL_XY)       current_v_y += ACCEL_XY;
            else if (target_v_y - current_v_y < -ACCEL_XY) current_v_y -= ACCEL_XY;
            else                                           current_v_y = target_v_y;

            // 平滑 W 轴 (旋转)
            if (target_v_w - current_v_w > ACCEL_W)       current_v_w += ACCEL_W;
            else if (target_v_w - current_v_w < -ACCEL_W) current_v_w -= ACCEL_W;
            else                                          current_v_w = target_v_w;

            // 3. 用平滑后的真实速度去更新虚拟坐标系 (伪闭环推进)
            Current_Pose.x += current_v_x * 0.01f; 
            Current_Pose.y += current_v_y * 0.01f;

            // ==========================================
            // 🔥 解放旋转限制 & 死区补偿
            // ==========================================
            // 把以前的 150 改成 300，让它转得利索点！
            if (current_v_w > 300.0f)  current_v_w = 300.0f;
            if (current_v_w < -300.0f) current_v_w = -300.0f;
            
            float min_turn_speed = 70.0f; // 略微调大防卡死
            if (fabs(err_w) > 2.0f) {
                if (current_v_w > 0 && current_v_w < min_turn_speed) current_v_w = min_turn_speed;
                if (current_v_w < 0 && current_v_w > -min_turn_speed) current_v_w = -min_turn_speed;
            }

            // 4. 世界坐标系 -> 车身坐标系 转换
            float rad = Current_Pose.angle * DEG_TO_RAD;
            float v_robot_x = current_v_x * cos(rad) + current_v_y * sin(rad);
            float v_robot_y = -current_v_x * sin(rad) + current_v_y * cos(rad);

            // 5. 叠加底层抗偏补偿
            v_robot_x -= fabs(current_v_w) * 0.15f; 

            // 6. 综合到达判断
            if (fabs(err_x) < 5.0f && fabs(err_y) < 5.0f && fabs(err_w) < 2.0f) {
                Run_Mode = MODE_IDLE; 
                v_robot_x = 0.0f; 
                v_robot_y = 0.0f; 
                current_v_w = 0.0f;
                // 到达后清空速度状态和积分项
                current_v_x = 0; current_v_y = 0; current_v_w = 0;
                fuzzy_pid_x.error_sum = 0;
                fuzzy_pid_y.error_sum = 0;
                fuzzy_pid_w.error_sum = 0;
            }

            // 7. 发送给底层执行
            Mecanum_Apply(v_robot_x, v_robot_y, current_v_w);
        }
		
        osDelay(10); // 100Hz
    }
}

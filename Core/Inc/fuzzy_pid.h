#ifndef __FUZZY_PID_H
#define __FUZZY_PID_H

#ifdef __cplusplus
extern "C" {
#endif

// 模糊PID结构体
typedef struct {
    // --- 基础参数 (你需要设置的) ---
    float kp0, ki0, kd0;    // 初始的基础PID参数
    float out_max, out_min; // 输出限幅 (比如PWM的最大最小值，例如 1000 和 -1000)
    
    // --- 缩放因子 (决定AI调整的力度，我会在后面教你怎么设) ---
    float Ke;   // 误差比例因子
    float Kec;  // 误差变化率比例因子
    float Kkp;  // Kp 补偿力度
    float Kki;  // Ki 补偿力度
    float Kkd;  // Kd 补偿力度

    // --- 运行状态 (自动计算，不用管) ---
    float target;           // 目标值
    float actual;           // 实际测量值
    float error;            // 当前误差
    float error_last;       // 上次误差
    float error_sum;        // 误差积分
    float kp, ki, kd;       // 实时调整后的最终PID参数
    float output;           // 最终输出给硬件的控制量

} FuzzyPID_TypeDef;

// 初始化函数
void FuzzyPID_Init(FuzzyPID_TypeDef *pid, float kp0, float ki0, float kd0, float out_max, float out_min);

// 设置AI调整力度
void FuzzyPID_SetScaleFactors(FuzzyPID_TypeDef *pid, float Ke, float Kec, float Kkp, float Kki, float Kkd);

// 核心计算函数 (放在定时器中断里高频调用)
float FuzzyPID_Compute(FuzzyPID_TypeDef *pid, float target, float actual);

#ifdef __cplusplus
}
#endif

#endif

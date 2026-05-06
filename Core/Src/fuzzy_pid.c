#include "fuzzy_pid.h"
#include <math.h>

// 限制变量范围的宏
#define LIMIT(x, min, max) ((x) < (min) ? (min) : ((x) > (max) ? (max) : (x)))

// 专家规则表：控制Kp (7x7矩阵)
const float rule_kp[7][7] = {
    { 3,  3,  2,  2,  1,  0,  0},
    { 3,  3,  2,  1,  1,  0, -1},
    { 2,  2,  2,  1,  0, -1, -1},
    { 2,  2,  1,  0, -1, -2, -2},
    { 1,  1,  0, -1, -1, -2, -2},
    { 1,  0, -1, -2, -2, -2, -3},
    { 0,  0, -2, -2, -2, -3, -3}
};

// 专家规则表：控制Ki (7x7矩阵)
const float rule_ki[7][7] = {
    {-3, -3, -2, -2, -1,  0,  0},
    {-3, -3, -2, -1, -1,  0,  0},
    {-3, -2, -2, -1,  0,  1,  1},
    {-2, -2, -1,  0,  1,  2,  2},
    {-2, -1,  0,  1,  1,  2,  3},
    { 0,  0,  1,  1,  2,  3,  3},
    { 0,  0,  1,  2,  2,  3,  3}
};

// 专家规则表：控制Kd (7x7矩阵)
const float rule_kd[7][7] = {
    { 1, -1, -3, -3, -3, -2,  1},
    { 1, -1, -3, -3, -2, -1,  0},
    { 0, -1, -2, -2, -1, -1,  0},
    { 0, -1, -1, -1, -1, -1,  0},
    { 0,  0,  0,  0,  0,  0,  0},
    { 3, -1,  1,  1,  1,  1,  3},
    { 3,  2,  2,  2,  1,  1,  3}
};

// 初始化PID参数
void FuzzyPID_Init(FuzzyPID_TypeDef *pid, float kp0, float ki0, float kd0, float out_max, float out_min) {
    pid->kp0 = kp0;
    pid->ki0 = ki0;
    pid->kd0 = kd0;
    pid->out_max = out_max;
    pid->out_min = out_min;
    
    pid->error_last = 0.0f;
    pid->error_sum = 0.0f;
    pid->output = 0.0f;
    
    // 默认缩放因子 (后期根据具体对象微调)
    FuzzyPID_SetScaleFactors(pid, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
}

void FuzzyPID_SetScaleFactors(FuzzyPID_TypeDef *pid, float Ke, float Kec, float Kkp, float Kki, float Kkd) {
    pid->Ke = Ke;
    pid->Kec = Kec;
    pid->Kkp = Kkp;
    pid->Kki = Kki;
    pid->Kkd = Kkd;
}

// 核心计算函数
float FuzzyPID_Compute(FuzzyPID_TypeDef *pid, float target, float actual) {
    pid->target = target;
    pid->actual = actual;
    pid->error = target - actual;
    
    float ec = pid->error - pid->error_last; // 误差变化率

    // 1. 模糊化映射到 [-3, 3] 区间
    float e_fuzzy = LIMIT(pid->error * pid->Ke, -3.0f, 3.0f);
    float ec_fuzzy = LIMIT(ec * pid->Kec, -3.0f, 3.0f);

    // 计算在模糊表中的索引 (向下取整再加3，映射到 0~6)
    int e_idx = (int)floorf(e_fuzzy) + 3;
    int ec_idx = (int)floorf(ec_fuzzy) + 3;
    
    // 防越界保护
    e_idx = LIMIT(e_idx, 0, 5);
    ec_idx = LIMIT(ec_idx, 0, 5);

    // 计算隶属度 (距离两端节点的比例)
    float e_frac = e_fuzzy - floorf(e_fuzzy);
    float ec_frac = ec_fuzzy - floorf(ec_fuzzy);

    // 2. 查表并进行双线性插值 (AI推理过程)
    float delta_kp = 
        (1 - e_frac) * (1 - ec_frac) * rule_kp[e_idx][ec_idx] +
        e_frac * (1 - ec_frac) * rule_kp[e_idx + 1][ec_idx] +
        (1 - e_frac) * ec_frac * rule_kp[e_idx][ec_idx + 1] +
        e_frac * ec_frac * rule_kp[e_idx + 1][ec_idx + 1];

    float delta_ki = 
        (1 - e_frac) * (1 - ec_frac) * rule_ki[e_idx][ec_idx] +
        e_frac * (1 - ec_frac) * rule_ki[e_idx + 1][ec_idx] +
        (1 - e_frac) * ec_frac * rule_ki[e_idx][ec_idx + 1] +
        e_frac * ec_frac * rule_ki[e_idx + 1][ec_idx + 1];

    float delta_kd = 
        (1 - e_frac) * (1 - ec_frac) * rule_kd[e_idx][ec_idx] +
        e_frac * (1 - ec_frac) * rule_kd[e_idx + 1][ec_idx] +
        (1 - e_frac) * ec_frac * rule_kd[e_idx][ec_idx + 1] +
        e_frac * ec_frac * rule_kd[e_idx + 1][ec_idx + 1];

    // 3. 计算最终的PID参数
    pid->kp = pid->kp0 + delta_kp * pid->Kkp;
    pid->ki = pid->ki0 + delta_ki * pid->Kki;
    pid->kd = pid->kd0 + delta_kd * pid->Kkd;

    // 防止参数出现负数等异常情况 (根据实际系统，有些系统的参数必须为正)
    if(pid->kp < 0) pid->kp = 0;
    if(pid->ki < 0) pid->ki = 0;
    if(pid->kd < 0) pid->kd = 0;

    // 4. 标准位置式 PID 计算
    pid->error_sum += pid->error;
    
    // 简单的积分抗饱和保护
    if(pid->error_sum > 2000.0f) pid->error_sum = 2000.0f;
    if(pid->error_sum < -2000.0f) pid->error_sum = -2000.0f;

    pid->output = (pid->kp * pid->error) + 
                  (pid->ki * pid->error_sum) + 
                  (pid->kd * ec);

    // 输出限幅
    pid->output = LIMIT(pid->output, pid->out_min, pid->out_max);

    // 更新上次误差
    pid->error_last = pid->error;

    return pid->output;
}

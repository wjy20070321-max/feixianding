#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H

#include "main.h"    
#include <stdint.h>  

// --- 颜色定义 ---
typedef enum {
    COLOR_NONE  = 0,
	BLOCK_NONE  = 0, 
    COLOR_BLACK = 1,
    COLOR_WHITE = 2,
    COLOR_RED   = 3,
    COLOR_GREEN = 4,
    COLOR_BLUE  = 5,
    BLOCK_A     = 6, // 任务二标识块
    BLOCK_B     = 7,
    BLOCK_C     = 8
} BlockColor_e;

// 声明两个查表函数，供主逻辑调用
void Get_Task1_Sequence(uint8_t qr_code_num, BlockColor_e *output_array);
void Get_Task2_Sequence(uint8_t qr_code_num, BlockColor_e *output_array);

// --- 树莓派反馈定义 ---
typedef struct {
    float dx;         // X轴偏差 (mm)
    float dy;         // Y轴偏差 (mm)
    int   push_mm;  // 这一把要顶进去多深 (mm)
    int   ring_id;    // 识别到的圆环ID (用于校验)
} Vision_Adjust_t;

// --- 舵机高度定义 (根据实际调试修改，此处指舵机转动角度）---
#define LIFT_HEIGHT_GROUND  0    // 贴地 (任务一)
#define LIFT_HEIGHT_LOW     0   // 季军台
#define LIFT_HEIGHT_MID     40  // 亚军台
#define LIFT_HEIGHT_HIGH     56  // 冠军台

// --- 转盘参数 ---
#define SLOT_ANGLE_STEP     72   // 360度 / 5个槽

#endif

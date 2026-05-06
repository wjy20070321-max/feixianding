#ifndef __APP_MOTION_H
#define __APP_MOTION_H

#include "stdint.h"
#include "main.h"

// --- 宏定义：给 Logic 层用的 ---
// 判断是否到达目标 (0=忙, 1=到位)
uint8_t Motion_Is_Arrived(void);

// --- 1. 绝对定位 (盲跑) ---
// x, y: 场地坐标 (mm)
void Motion_Go_To(float x, float y, float target_angle);

// --- 2. 相对定位 (视觉微调) ---
// dx, dy: 相对于当前车身的偏差 (mm)
// 比如树莓派说：向右10mm，向前5mm -> dx=10, dy=5
void Motion_Adjust(float dx, float dy);

// --- 3. 开环动作 (顶物块) ---
// speed: 速度 (mm/s), time_ms: 持续时间
// logic层不需要管坐标，只管顶进去
void Motion_Push_Time(float speed, uint32_t time_ms);

// 开环运动 (盲跑)
// dist_mm: 距离(毫米)，正数前进，负数后退
// speed_mm_s: 速度
void Motion_Move_OpenLoop(int dist_mm, int speed_mm_s);

// 视觉微调 (相对移动)
// dx, dy: 相对当前位置的偏差
void Motion_Adjust(float dx, float dy);

// 停车
void Motion_Stop(void);

// --- 4. 任务入口 ---
// 在 freertos.c 的 StartTaskMotion 中调用
void Task_Motion_Entry(void);

// --- 绝对定位 (盲跑) ---
void Motion_Go_To(float x, float y, float target_angle);

// --- 纯角度闭环 (原地旋转) ---  <-- 新增这句
void Motion_Turn_To(float target_angle);

#endif

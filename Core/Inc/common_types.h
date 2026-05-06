#ifndef __COMMON_TYPES_H__
#define __COMMON_TYPES_H__

#include "main.h"

// 电机ID定义
#define MOTOR_LF  1  // 左前
#define MOTOR_RF  2  // 右前
#define MOTOR_LB  3  // 左后
#define MOTOR_RB  4  // 右后

// 电机控制模式
typedef enum {
    MOTOR_MODE_SPEED = 0, // 速度模式 (连续运动)
    MOTOR_MODE_POSITION   // 位置模式 (走指定步数)
} MotorMode_t;

#endif

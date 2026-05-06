// main_controller.h
#ifndef __MAIN_CONTROLLER_H__
#define __MAIN_CONTROLLER_H__

#include "main.h"
#include "mecanum_controller.h"
#include "pid_controller.h"

// 运动模式定义
typedef enum {
    CTRL_MODE_IDLE = 0,
    CTRL_MODE_OPEN_LOOP,
    CTRL_MODE_POSITION_PID
} ControlMode_t;

// 主控制器接口
void Main_Controller_Init(void);
void Main_Controller_Move_OpenLoop(float distance, float speed);
void Main_Controller_Move_To_Position(float x, float y, float angle);
void Main_Controller_Stop(void);
void Main_Controller_Adjust_Position(float dx, float dy);
uint8_t Main_Controller_Is_Arrived(void);
void Main_Controller_Task(void);

#endif

#ifndef __APP_RFID_H
#define __APP_RFID_H

#include "main.h"
#include "app_config.h" // 包含 BlockColor_e 的定义

// --- 全局变量导出 (供 main.c 中断调用) ---
extern uint8_t RFID_RxByte;

// --- 核心函数 ---
void RFID_Init(void);
void RFID_Process_RxByte(uint8_t data); // 串口处理函数
BlockColor_e RFID_Get_Result(void);     // 获取识别结果

#endif

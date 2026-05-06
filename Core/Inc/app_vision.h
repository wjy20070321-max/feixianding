#ifndef __APP_VISION_H
#define __APP_VISION_H

#include "main.h"

extern uint8_t Vision_RxByte;
void Vision_Process_RxByte(uint8_t data);

// --- 变量导出 ---
// 扫码结果字符串
extern char Vision_QR_String[32];
// 圆环识别到的字母
extern char Vision_Ring_Letter;

// --- 标志位 ---
// 检查这两个函数返回值来判断是否有新数据
uint8_t Vision_Is_QR_Ready(void);
uint8_t Vision_Is_Ring_Ready(void);

// --- 动作指令 ---
// 发送 0x01: 让树莓派扫码
void Vision_Send_Scan_QR(void);

// 发送 0x02: 让树莓派开始找环
void Vision_Send_Find_Ring(void);

// 发送 0x00: 让树莓派待机
void Vision_Send_Stop(void);

// --- 数据获取 ---
// 获取最新的微调数据 (返回 1 表示获取成功，0 表示没新数据)
uint8_t Vision_Get_Ring_Delta(float *dx, float *dy);

// --- 初始化 (放在 main.c) ---
void Vision_Init(void);
// 补充缺失的函数声明
uint8_t Vision_Get_Color_Result(void);
void Vision_Send_Identify_Color(void);
void Vision_Clear_QR_Flag(void); // 如果有这个函数的话


// ✅ 保留这个查表函数声明
const char* Vision_Get_Color_Name(uint8_t color_id);
#endif

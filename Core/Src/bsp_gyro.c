#include "bsp_gyro.h"
#include "usart.h" 

#define GYRO_UART    &huart6

// --- 关键修改：全局变量（取消static，Debug可见）---
uint8_t Gyro_RxByte;    
float Raw_Yaw = 0.0f;       // 取消static，extern能引用
float Software_Offset = 0.0f; 
volatile uint32_t debug_rx_count = 0;

// 内部变量（保留static）
static uint8_t RxBuffer[11];    
static uint8_t RxState = 0;     
static uint8_t RxCount = 0;     

// 初始化：开启中断接收
void BSP_Gyro_Init(void) {
    // 开启中断接收1个字节，收到后触发回调
    HAL_UART_Receive_IT(GYRO_UART, &Gyro_RxByte, 1);
}

void Gyro_Set_Zero(void) {
    Software_Offset = Raw_Yaw;
}

float Gyro_Get_Angle(void) {
    float angle = Raw_Yaw - Software_Offset;
    if(angle > 180.0f)  angle -= 360.0f;
    if(angle < -180.0f) angle += 360.0f;
    return angle;
}

// 处理接收的单字节（中断回调里调用）
void Gyro_Process_RxByte(uint8_t data) {
	
	debug_rx_count++;
	
    switch (RxState) {
        case 0: // 等待帧头0x55
            if (data == 0x55) {
                RxBuffer[0] = data;
                RxState = 1;
            }
            break;
            
        case 1: // 等待角度帧标识0x53
            if (data == 0x53) {
                RxBuffer[1] = data;
                RxState = 2;
                RxCount = 2; 
            } else {
                RxState = 0; // 非角度帧，重置
            }
            break;
            
        case 2: // 接收剩余9个数据字节
            RxBuffer[RxCount] = data;
            RxCount++;
            
            if (RxCount >= 11) { // 收到完整11字节帧
                // 解析Yaw角（官方公式）
                int16_t temp = (int16_t)((RxBuffer[7] << 8) | RxBuffer[6]);
                Raw_Yaw = (float)temp / 32768.0f * 180.0f;
                
                // 重置状态，准备接收下一帧
                RxState = 0; 
                RxCount = 0;
            }
            break;
            
        default:
            RxState = 0;
            RxCount = 0;
            break;
    }
}

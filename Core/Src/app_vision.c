#include "app_vision.h"
#include "usart.h"
#include "string.h"
#include "stm32f4xx_hal.h" 

// ================= 配置 =================
#define VISION_UART       &huart1  
#define DATA_TIMEOUT_MS   200       // 数据超时时间 (毫秒)
// =======================================

// ================= 调试观测变量 【新增】 =================
// 这些变量建议在 Keil/CubeIDE 的 Live Watch 窗口实时监控
volatile uint32_t Debug_Vision_RxCount = 0;   // 成功接收的合法数据包总数
volatile uint32_t Debug_Vision_ErrCount = 0;  // 校验和错误次数
volatile float    Debug_View_Dx = 0.0f;       // 实时查看的 Dx
volatile float    Debug_View_Dy = 0.0f;// 实时查看的 Dy

// ================= 调试专用全局变量 =================
// 只要进了中断处理函数，这个数就+1
volatile uint32_t Debug_Vision_IRQ_Count = 0; 

// 只要成功解析了一帧完整数据，这个数就+1
volatile uint32_t Debug_Vision_Packet_Count = 0; 

// 实时显示当前收到的字节
volatile uint8_t  Debug_Last_Byte = 0; 

// 实时显示状态机状态
volatile uint8_t  Debug_Current_State = 0; 

// ✅ 终极测试变量：用 volatile 强制编译器不优化
// 只要进了 USART1 中断，这个数就会疯狂增加
volatile uint32_t Ultimate_Test_Counter = 0;

// ================= 调试校验和专用 =================
volatile uint8_t Debug_Calc_Checksum = 0; // 单片机算出来的校验和
volatile uint8_t Debug_Recv_Checksum = 0; // 数据包里收到的校验和

// 全局变量
uint8_t Vision_RxByte; 

// 内部变量
static uint8_t RxBuffer[64];
static uint8_t RxState = 0;
static uint8_t RxIndex = 0;
static uint8_t RxDataLen = 0;
static uint8_t RxCmdID = 0;
static uint8_t RxChecksum = 0; 

// 解析结果存储
char Vision_QR_String[32] = {0};
char Vision_Ring_Letter = ' '; 
uint8_t Vision_Color_Result = 0; 

// 数据存储
static float Ring_Dx = 0, Ring_Dy = 0; 
static uint32_t Last_Ring_Update_Tick = 0; 
static uint32_t Last_Color_Update_Tick = 0; 

// 标志位
static uint8_t Flag_QR_Ready = 0;
static uint8_t Flag_Color_Ready = 0; 

// 联合体
typedef union {
    float f_val;
    uint8_t b_val[4];
} FloatByte_t;

// ================= 初始化 =================
void Vision_Init(void) {
    // 开启第一次中断接收
    HAL_UART_Receive_IT(VISION_UART, &Vision_RxByte, 1);
}

// ================= 发送函数  =================
static void Send_Cmd(uint8_t cmd) {
    uint8_t packet[5];
    packet[0] = 0xA5; 
    packet[1] = cmd;  
    packet[2] = 0x00; 
    packet[3] = (uint8_t)(cmd + 0x00); 
    packet[4] = 0x5A; 
    
    HAL_UART_Transmit(VISION_UART, packet, 5, 10);
}      
void Vision_Send_Scan_QR(void) {
    Flag_QR_Ready = 0;              
    memset(Vision_QR_String, 0, 32);
    Send_Cmd(0x01); 
}

void Vision_Send_Find_Ring(void) {
    Send_Cmd(0x02); 
}

void Vision_Send_Identify_Color(void) {
    Flag_Color_Ready = 0;
    Vision_Color_Result = 0;
    Send_Cmd(0x03); 
}

void Vision_Send_Stop(void) {
    Send_Cmd(0x00); 
}

// ================= 接收解析核心 =================

static void Parse_Data(uint8_t cmd, uint8_t* data, uint8_t len) {
    
    // ==========================================
    // ✅ 埋点 2：只要成功解析了一帧，这个数就+1
    // ==========================================
    Debug_Vision_Packet_Count++; 
    // --- 情况1: 收到二维码 (CMD: 0x11) ---
    if (cmd == 0x11) {
        if (len > 31) len = 31;
        memcpy(Vision_QR_String, data, len);
        Vision_QR_String[len] = '\0'; 
        Flag_QR_Ready = 1; 
    }
    
    // --- 情况2: 收到圆环坐标 (CMD: 0x12) ---
    else if (cmd == 0x12 && len >= 8) {
        FloatByte_t convert;
        
        // 1. 解析 dx (bytes 0-3)
        convert.b_val[0] = data[0]; convert.b_val[1] = data[1];
        convert.b_val[2] = data[2]; convert.b_val[3] = data[3];
        Ring_Dx = convert.f_val;
        
        // 2. 解析 dy (bytes 4-7)
        convert.b_val[0] = data[4]; convert.b_val[1] = data[5];
        convert.b_val[2] = data[6]; convert.b_val[3] = data[7];
        Ring_Dy = convert.f_val;
        
        // 【新增】更新调试变量，方便直观查看
        Debug_View_Dx = Ring_Dx;
        Debug_View_Dy = Ring_Dy;
        
        Last_Ring_Update_Tick = HAL_GetTick(); 
    }
    
    // --- 情况3: 收到颜色识别结果 (CMD: 0x13) ---
    else if (cmd == 0x13 && len >= 1) {
        Vision_Color_Result = data[0];
        Flag_Color_Ready = 1;
        Last_Color_Update_Tick = HAL_GetTick();
    }
}

// 状态机处理 
void Vision_Process_RxByte(uint8_t data) {
    // ==========================================
    // ✅ 把内部变量的值同步给全局调试变量
    // ==========================================
    extern volatile uint32_t Debug_Vision_IRQ_Count;
    extern volatile uint8_t  Debug_Last_Byte;
    extern volatile uint8_t  Debug_Current_State;

    // ==========================================
    // ✅ 埋点 1：记录收到的字节和状态
    // ==========================================
    Debug_Vision_IRQ_Count++; // 只要进了这个函数，计数+1
    Debug_Last_Byte = data;    // 记录最后收到的一个字节
    Debug_Current_State = RxState; // 记录当前状态

    switch (RxState) {
        case 0: // Header 0xA5
            if (data == 0xA5) { 
                RxState = 1; 
                RxChecksum = 0; 
            }
            break;
            
        case 1: // ID
            RxCmdID = data;
            RxChecksum += data; 
            RxState = 2;
            break;
            
        case 2: // Len
            RxDataLen = data;
            RxChecksum += data; 
            
            if (RxDataLen > 60) { 
                RxState = 0; 
            } else if (RxDataLen == 0) {
                RxState = 4; 
            } else {
                RxState = 3; 
                RxIndex = 0;
            }
            break;
            
        case 3: // Data
            RxBuffer[RxIndex++] = data;
            RxChecksum += data; 
            if (RxIndex >= RxDataLen) {
                RxState = 4;
            }
            break;
        
        case 4: // Checksum
            if (data == RxChecksum) {
                RxState = 5; 
            } else {
                Debug_Vision_ErrCount++; // 【新增】校验失败！错误计数器+1
                RxState = 0; 
            }
            break;
            
        case 5: // Tail 0x5A
            if (data == 0x5A) {
                Parse_Data(RxCmdID, RxBuffer, RxDataLen); 
                // ✅ 加这一行：成功解析包数+1
                Debug_Vision_Packet_Count++;
            }
            RxState = 0; 
            break;
            
        default:
            RxState = 0;
            break;
    }
}

// ================= 外部接口 =================

uint8_t Vision_Is_QR_Ready(void) {
    return Flag_QR_Ready;
}

uint8_t Vision_Get_Color_Result(void) {
    if (Flag_Color_Ready == 0) {
        return 0; 
    }
    if ((HAL_GetTick() - Last_Color_Update_Tick) > DATA_TIMEOUT_MS) {
        Flag_Color_Ready = 0; 
        return 0; 
    }
    Flag_Color_Ready = 0; 
    return Vision_Color_Result;
}

uint8_t Vision_Get_Ring_Delta(float *dx, float *dy) {
    if ((HAL_GetTick() - Last_Ring_Update_Tick) > DATA_TIMEOUT_MS) {
        return 0; 
    }
    *dx = Ring_Dx;
    *dy = Ring_Dy;
    return 1; 
}

// 在 app_vision.c 中加上这个函数：
void Vision_Clear_QR_Flag(void) {
    Flag_QR_Ready = 0;
}

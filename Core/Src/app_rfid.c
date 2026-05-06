#include "app_rfid.h"
#include "usart.h" // 确保包含 huart4

// ================= 配置 =================
#define RFID_UART       &huart4

// 假设协议包头包尾 (根据硬件修改)
#define RFID_HEAD       0x02 
#define RFID_TAIL       0x03

// ================= 内部变量 =================
uint8_t RFID_RxByte; // 接收缓冲字节

static uint8_t RxBuffer[10];
static uint8_t RxState = 0;
static uint8_t RxIndex = 0;

static uint32_t Latest_UID = 0;    // 最新读到的原始UID
static uint8_t  Is_New_Card = 0;   // 新卡标志位

// ================= 映射表 (UID -> 枚举) =================
typedef struct {
    uint32_t uid;
    BlockColor_e type;
} UID_Map_t;

// 【重要】请在这里填入实测到的卡号
// 建议先运行程序，用串口打印 Latest_UID 的值，然后填入这里
static const UID_Map_t UID_Map_List[] = {
    { 0x1A2B3C4D, COLOR_RED },    // 示例：红色块的卡号
    { 0x5E6F7A8B, COLOR_GREEN },  // 示例：绿色块的卡号
    { 0x99887766, COLOR_BLUE },   // 示例：蓝色块的卡号
    { 0x11111111, COLOR_BLACK },
    { 0x22222222, COLOR_WHITE },
    { 0xAAAAAAAA, BLOCK_A },      // 任务二 A
    { 0xBBBBBBBB, BLOCK_B },      // 任务二 B
    { 0xCCCCCCCC, BLOCK_C }       // 任务二 C
};

#define MAP_SIZE (sizeof(UID_Map_List) / sizeof(UID_Map_t))

// ================= 内部函数 =================

// 查表转换
static BlockColor_e Internal_UID_To_Enum(uint32_t uid) {
    for (int i = 0; i < MAP_SIZE; i++) {
        if (UID_Map_List[i].uid == uid) {
            return UID_Map_List[i].type;
        }
    }
    return COLOR_NONE; // 未知卡片
}

// ================= 核心逻辑 =================

void RFID_Init(void) {
    // 开启 UART4 接收
    HAL_UART_Receive_IT(RFID_UART, &RFID_RxByte, 1);
}

// 处理函数 (在 main.c 的中断里调用)
void RFID_Process_RxByte(uint8_t data) {
    switch (RxState) {
        case 0: // 找包头
            if (data == RFID_HEAD) {
                RxState = 1;
                RxIndex = 0;
            }
            break;

        case 1: // 接收数据 (假设卡号是4字节)
            RxBuffer[RxIndex++] = data;
            // 如果你的协议还有校验位，长度要增加
            if (RxIndex >= 4) { 
                RxState = 2;
            }
            break;

        case 2: // 找包尾 (或者校验)
            if (data == RFID_TAIL) {
                // 解析 UID (大端模式: High Byte First)
                uint32_t temp_uid = (RxBuffer[0] << 24) | 
                                    (RxBuffer[1] << 16) | 
                                    (RxBuffer[2] << 8)  | 
                                    RxBuffer[3];
                
                Latest_UID = temp_uid;
                Is_New_Card = 1;
            }
            RxState = 0; // 复位
            break;

        default:
            RxState = 0;
            break;
    }
}

// 对外接口：获取结果
BlockColor_e RFID_Get_Result(void) {
    if (Is_New_Card) {
        Is_New_Card = 0; // 清除标志
        return Internal_UID_To_Enum(Latest_UID);
    }
    return COLOR_NONE;
}

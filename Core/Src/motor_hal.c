#include "motor_hal.h"
// #include "tim.h" 

// ===============================================
// 外部定时器句柄声明
// ===============================================
extern TIM_HandleTypeDef htim1; // 对应电机2 (右前)
extern TIM_HandleTypeDef htim3; // 对应电机4 (右后)
extern TIM_HandleTypeDef htim4; // 对应电机1 (左前)
extern TIM_HandleTypeDef htim8; // 对应电机3 (左后)

// ===============================================
// 硬件映射配置 (定时器)
// ===============================================
// 索引对应关系：
// [0]: 无效
// [1]: LF (左前) -> TIM4
// [2]: RF (右前) -> TIM1
// [3]: LB (左后) -> TIM8
// [4]: RB (右后) -> TIM3
static TIM_HandleTypeDef* Motor_Timers[5] = {NULL, &htim4, &htim1, &htim8, &htim3};

// ===============================================
// IO 操作宏定义 (根据 RC接线(3).docx 修改)
// ===============================================

// --- 电机 1 (左前 LF) ---
// PUL: PD12, DIR: PD10, ENA: PD11
#define M1_PUL_PORT  GPIOD
#define M1_PUL_PIN   GPIO_PIN_12
#define M1_DIR_PORT  GPIOD
#define M1_DIR_PIN   GPIO_PIN_10
#define M1_ENA_PORT  GPIOD
#define M1_ENA_PIN   GPIO_PIN_11

// --- 电机 2 (右前 RF) ---
// PUL: PA7, DIR: PC5, ENA: PC4
#define M2_PUL_PORT  GPIOA
#define M2_PUL_PIN   GPIO_PIN_7
#define M2_DIR_PORT  GPIOC
#define M2_DIR_PIN   GPIO_PIN_5
#define M2_ENA_PORT  GPIOC
#define M2_ENA_PIN   GPIO_PIN_4

// --- 电机 3 (左后 LB) ---
// PUL: PA5, DIR: PA4, ENA: PA6
#define M3_PUL_PORT  GPIOA
#define M3_PUL_PIN   GPIO_PIN_5
#define M3_DIR_PORT  GPIOA
#define M3_DIR_PIN   GPIO_PIN_4
#define M3_ENA_PORT  GPIOA
#define M3_ENA_PIN   GPIO_PIN_6

// --- 电机 4 (右后 RB) ---
// PUL: PC6, DIR: PD1, ENA: PD3
#define M4_PUL_PORT  GPIOC
#define M4_PUL_PIN   GPIO_PIN_6
#define M4_DIR_PORT  GPIOD
#define M4_DIR_PIN   GPIO_PIN_1
#define M4_ENA_PORT  GPIOD
#define M4_ENA_PIN   GPIO_PIN_3

// ===============================================
// 宏封装：方向写入
// ===============================================
#define M1_DIR_WRITE(x)  HAL_GPIO_WritePin(M1_DIR_PORT, M1_DIR_PIN, (x))
#define M2_DIR_WRITE(x)  HAL_GPIO_WritePin(M2_DIR_PORT, M2_DIR_PIN, (x))
#define M3_DIR_WRITE(x)  HAL_GPIO_WritePin(M3_DIR_PORT, M3_DIR_PIN, (x))
#define M4_DIR_WRITE(x)  HAL_GPIO_WritePin(M4_DIR_PORT, M4_DIR_PIN, (x))

// ===============================================
// 宏封装：脉冲翻转 (最关键的控制)
// ===============================================
#define M1_PUL_TOGGLE()  HAL_GPIO_TogglePin(M1_PUL_PORT, M1_PUL_PIN)
#define M2_PUL_TOGGLE()  HAL_GPIO_TogglePin(M2_PUL_PORT, M2_PUL_PIN)
#define M3_PUL_TOGGLE()  HAL_GPIO_TogglePin(M3_PUL_PORT, M3_PUL_PIN)
#define M4_PUL_TOGGLE()  HAL_GPIO_TogglePin(M4_PUL_PORT, M4_PUL_PIN)

// ===============================================
// 宏封装：使能写入
// ===============================================
#define M1_ENA_WRITE(x)  HAL_GPIO_WritePin(M1_ENA_PORT, M1_ENA_PIN, (x))
#define M2_ENA_WRITE(x)  HAL_GPIO_WritePin(M2_ENA_PORT, M2_ENA_PIN, (x))
#define M3_ENA_WRITE(x)  HAL_GPIO_WritePin(M3_ENA_PORT, M3_ENA_PIN, (x))
#define M4_ENA_WRITE(x)  HAL_GPIO_WritePin(M4_ENA_PORT, M4_ENA_PIN, (x))


// ===============================================
// 函数实现
// ===============================================

void HAL_Motor_Init(void) {
    // 1. 初始化使能引脚 (ENA)
    // 通常 ENA 悬空就是使能，但为了保险，我们手动拉高或拉低
    // 假设：高电平使能 (或者低电平使能，请根据驱动器实际情况修改)
    // Emm V5.0 说明书通常是 ENA+ 接 3.3V，ENA- 接单片机引脚。
    // 如果单片机直接接 ENA，通常 GPIO_PIN_SET 是使能。
    
    GPIO_PinState enable_state = GPIO_PIN_SET; // 假设高电平使能
    
    M1_ENA_WRITE(enable_state);
    M2_ENA_WRITE(enable_state);
    M3_ENA_WRITE(enable_state);
    M4_ENA_WRITE(enable_state);
    
    // 2. 确保所有 DIR 和 PUL 初始为低
    M1_DIR_WRITE(GPIO_PIN_RESET); 
    M2_DIR_WRITE(GPIO_PIN_RESET); 
    M3_DIR_WRITE(GPIO_PIN_RESET); 
    M4_DIR_WRITE(GPIO_PIN_RESET);
	
    HAL_GPIO_WritePin(M1_PUL_PORT, M1_PUL_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(M2_PUL_PORT, M2_PUL_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(M3_PUL_PORT, M3_PUL_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(M4_PUL_PORT, M4_PUL_PIN, GPIO_PIN_RESET);
}

void HAL_Motor_SetDir(uint8_t motor_id, uint8_t dir) {
    // dir: 0 或 1
    GPIO_PinState state = (dir == 0) ? GPIO_PIN_RESET : GPIO_PIN_SET;
    
    switch(motor_id) {
        case 1: M1_DIR_WRITE(state); break;
        case 2: M2_DIR_WRITE(state); break;
        case 3: M3_DIR_WRITE(state); break;
        case 4: M4_DIR_WRITE(state); break;
    }
}

void HAL_Motor_TogglePulse(uint8_t motor_id) {
    switch(motor_id) {
        case 1: M1_PUL_TOGGLE(); break;
        case 2: M2_PUL_TOGGLE(); break;
        case 3: M3_PUL_TOGGLE(); break;
        case 4: M4_PUL_TOGGLE(); break;
    }
}

void HAL_Motor_SetTimerFreq(uint8_t motor_id, uint32_t freq_hz) {
    if (motor_id < 1 || motor_id > 4) return;
    TIM_HandleTypeDef *htim = Motor_Timers[motor_id];
    
    // 计算ARR。假设定时器时钟为1MHz (1us tick)
    // 频率 = 1,000,000 / ARR
    // 如果你在CubeMX里没把Prescaler设为84-1，这里的计算会错！
    if(freq_hz < 10) freq_hz = 10; 
    uint32_t arr = (1000000 / freq_hz);
    
    if(arr == 0) arr = 1;
    
    __HAL_TIM_SET_AUTORELOAD(htim, arr);
}

void HAL_Motor_StartTimer(uint8_t motor_id) {
    if (motor_id < 1 || motor_id > 4) return;
    HAL_TIM_Base_Start_IT(Motor_Timers[motor_id]);
}

void HAL_Motor_StopTimer(uint8_t motor_id) {
    if (motor_id < 1 || motor_id > 4) return;
    HAL_TIM_Base_Stop_IT(Motor_Timers[motor_id]);
}

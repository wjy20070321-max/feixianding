#include "cmsis_os.h"
#include "app_config.h"
#include "bsp_servo.h"   // 舵机驱动
#include "bsp_motor.h"   // 底盘驱动
#include "app_rfid.h"    // 读卡器
#include "app_mechanism.h"
#include "app_motion.h"

// ==========================================
// 全局变量：记忆库存
// ==========================================
// 记忆5个槽里的内容 (可能是颜色，也可能是BLOCK_A/B/C)
static BlockColor_e Slot_Memory[5] = {COLOR_NONE, COLOR_NONE, COLOR_NONE, COLOR_NONE, COLOR_NONE}; 
static uint8_t Current_Empty_Slot = 0;    // 当前准备装货的空槽编号 (0-4)

// ==========================================
// 核心辅助函数：通用查找
// ==========================================
// 无论你要找 红色(COLOR_RED) 还是 任务块A(BLOCK_A)，都用这个
int Find_Slot(BlockColor_e target) {
    for(int i=0; i<5; i++) {
        if(Slot_Memory[i] == target) {
            return i; // 找到了，返回槽位号
        }
    }
    return 0; // 没找到，默认返回0 (防止死机)
}

// (兼容旧代码的壳函数，如果其他地方有调用这个名字，不会报错)
int Find_Slot_By_Color(BlockColor_e target) {
    return Find_Slot(target);
}

// (兼容新代码的壳函数)
int Find_Slot_By_ID(BlockColor_e target) {
    return Find_Slot(target);
}

// ==========================================
//  动作零：转盘预备 (只转不推)
// ==========================================
void Mech_Turntable_Prepare(BlockColor_e target_item) {
    // 1. 查找目标在哪个槽
    int slot_id = Find_Slot(target_item);
    
    // 2. 设定舵机角度
    float target_angle = slot_id * SLOT_ANGLE_STEP;
    Servo_Set_Angle(SERVO_DISC, target_angle);
    
    // 不延时，后台执行
}

// ==========================================
//  动作一：任务一 RFID 进货
// ==========================================
void Mech_Action_Inbound(void) {
    // 1. 车身辅助入料
    Motion_Move_OpenLoop(100, 500); 
    osDelay(500); 
    
    // 2. 传感器识别并记忆
    BlockColor_e detected_color = RFID_Get_Result();
    Slot_Memory[Current_Empty_Slot] = detected_color; 
    
    // 3. 切换槽位
    Current_Empty_Slot++; 
    if(Current_Empty_Slot > 4) Current_Empty_Slot = 0; 
    
    float target_angle = Current_Empty_Slot * SLOT_ANGLE_STEP;
    Servo_Set_Angle(SERVO_DISC, target_angle);
    
    osDelay(500); 
}

// ==========================================
//  动作一：任务二 指定ID 进货 
// ==========================================
void Mech_Action_Inbound_With_ID(BlockColor_e id) {
    // 1. 物理进货动作 (跟上面一样，向前顶)
    Motion_Move_OpenLoop(100, 500); 
    osDelay(500);
    
    // 2. 不看传感器，直接信二维码
    Slot_Memory[Current_Empty_Slot] = id; 
    
    // 3. 切换槽位
    Current_Empty_Slot++; 
    if(Current_Empty_Slot > 4) Current_Empty_Slot = 0; 
    
    float target_angle = Current_Empty_Slot * SLOT_ANGLE_STEP;
    Servo_Set_Angle(SERVO_DISC, target_angle);
    
    osDelay(500);
}

// ==========================================
//  动作二：地面出货 (任务一)
// ==========================================
void Mech_Action_Outbound_Ground(BlockColor_e target_color, int push_mm) {
    // 1. 选弹
    int slot_id = Find_Slot(target_color);
    Servo_Set_Angle(SERVO_DISC, slot_id * SLOT_ANGLE_STEP);
    osDelay(600);
    
    // 2. 顶出去
    Motion_Move_OpenLoop(push_mm, 500);
    
    // 3. 缩回来
    Motion_Move_OpenLoop(-(push_mm + 50), 500);
    
    // 4. 清除库存
    Slot_Memory[slot_id] = BLOCK_NONE; // 使用 BLOCK_NONE 或 COLOR_NONE
}

// ==========================================
//  动作三：高空出货 (任务二)
// ==========================================
void Mech_Action_Outbound_High(BlockColor_e target_id, int height_pwm, int push_mm) {
    // 1. 举高
    Servo_Set_Angle(SERVO_LIFT, height_pwm);
    osDelay(1200); 
    
    // 2. 选弹 (查找 A/B/C 在哪个槽)
    int slot_id = Find_Slot(target_id);
    Servo_Set_Angle(SERVO_DISC, slot_id * SLOT_ANGLE_STEP);
    osDelay(500);
    
    // 3. 放置 
    Motion_Move_OpenLoop(push_mm, 300);       
    Motion_Move_OpenLoop(-(push_mm + 50), 500); 
    
    // 4. 清除库存
    Slot_Memory[slot_id] = BLOCK_NONE; 

    // 5. 趴下
    Servo_Set_Angle(SERVO_LIFT, LIFT_HEIGHT_GROUND);
    osDelay(1000);
}

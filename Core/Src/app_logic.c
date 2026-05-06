#include "app_logic.h"
#include "app_config.h"
#include "app_motion.h"
#include "app_mechanism.h"
#include "app_vision.h" // 假设有这个，用于扫码和对准
#include "cmsis_os.h"   // 用于 osDelay
#include <stdlib.h>
#include "app_track.h"
#include "mecanum_controller.h"

// ==========================================
// 1. 坐标数据库 (根据场地实测修改 !!!)
// ==========================================

typedef struct {
    float x;
    float y;
    float angle; // 车头朝向 (-180 ~ 180)
} Point_t;

// --- 常用点 ---
const Point_t P_HOME = {0, 0, 0};

// --- 任务一 (5个圆环) ---
const Point_t P_T1_QR      = {500,  500, 90};   // 任务一扫码点
const Point_t P_T1_PICKUP_NODES[5] = {
    {200, 200, 180}, // 第1个物块位置
    {250, 280, 160}, // 第2个 (假设走半圆，坐标和角度都在变)
    {350, 350, 135}, // 第3个
    {450, 280, 110}, // 第4个
    {500, 200, 90}   // 第5个
};

// 任务一：5个圆环的“粗调点” (车开到这里，然后开启视觉微调)
const Point_t P_T1_PLACE[5] = {
    {1000, 500,  0}, // 圆环 A
    {1000, 800,  0}, // 圆环 B
    {1000, 1100, 0}, // 圆环 C
    {1000, 1400, 0}, // 圆环 D
    {1000, 1700, 0}  // 圆环 E
};

// --- 任务二 (3个物块) ---
const Point_t P_T2_QR      = {1500, 500, 0};   // 任务二扫码点
const Point_t P_T2_PICKUP  = {1800, 200, 180}; // 任务二进货点

// 任务二：领奖台 (注意顺序：下标0=冠军/高, 1=亚军/中, 2=季军/低)
const Point_t P_T2_PODIUM[3] = {
    {2500, 1000, 90}, // 冠军 (High)
    {2500, 800,  90}, // 亚军 (Mid)
    {2500, 1200, 90}  // 季军 (Low)
};


// ==========================================
// 2. 状态机定义
// ==========================================
typedef enum {
    STEP_IDLE = 0,      // 待机
    STEP_WAIT_START,    // 等待PE0按键

    // --- 任务一 ---
    STEP_T1_GO_QR,      // 去扫码
    STEP_T1_SCAN_QR,    // 扫码中
    STEP_T1_PARSE,      // 解析任务
    
	STEP_T1_PREPARE_PICKUP, // 初始化进货计数器
    STEP_T1_GO_PICKUP_NODE, // 走到第 N 个进货点
    STEP_T1_EATING_NODE,    // 吃第 N 个
    STEP_T1_NEXT_PICKUP,    // 判断是否吃完5个
    
    STEP_T1_GO_PLACE,   // 去放置点
    STEP_T1_ALIGN,      // 视觉对准
    STEP_T1_ACTION,     // 执行放置
    STEP_T1_NEXT,       // 判断下一个

    // --- 任务二 ---
    STEP_T2_GO_QR,
    STEP_T2_SCAN_QR,
    STEP_T2_PARSE,
    
    STEP_T2_GO_PICKUP,
    STEP_T2_EATING,
    
    STEP_T2_GO_PODIUM,  // 去领奖台
	STEP_T2_ALIGN,      // 视觉对准
    STEP_T2_ACTION,     // 放置动作
    STEP_T2_NEXT,       // 判断下一个

    // --- 结束 ---
    STEP_HOME,
    STEP_FINISH
} Step_e;

// ==========================================
// 3. 全局变量
// ==========================================
static Step_e Current_Step = STEP_IDLE;	// 当前状态
	static uint32_t Step_Start_Tick = 0;	 // 状态开始时间戳

// 循环计数器
static uint8_t Idx_Place = 0;   // 0~4 (任务一圆环)
static uint8_t Idx_Pickup = 0;  // 0~4 (进货计数)
static uint8_t Idx_Podium = 0;  // 0~2 (任务二领奖台)

// 任务缓存
static BlockColor_e Task1_List[5]; // 存 A-E 的颜色
// 用于存储二维码解析出来的进货顺序 (例如: {BLOCK_C, BLOCK_A, BLOCK_B})
static BlockColor_e T2_Pickup_Queue[3];
// 映射表：第0站放Task列表里的第1个颜色(B)，第4站放第0个颜色(A)
// 对应关系: A点->B物, B点->C物, C点->D物, D点->E物, E点->A物
const uint8_t Task1_Sequence[5] = {1, 2, 3, 4, 0};

//// 树莓派反馈结果
//static Vision_Adjust_t Vis_Res;

// ==========================================
// 4. 辅助函数
// ==========================================

// 切换状态并重置计时器
static void GoTo(Step_e step) {
    Current_Step = step;
    Step_Start_Tick = HAL_GetTick();	// 记录状态开始时间
}

// 检查是否超时 (单位ms)
static uint8_t Is_Timeout(uint32_t ms) {
    return ((HAL_GetTick() - Step_Start_Tick) > ms);
}

// ==========================================
// 5. 核心逻辑 (在 FreeRTOS 任务中调用)
// ==========================================
void Logic_Run(void) {
    
	// 视觉相关临时变量
    float v_dx = 0, v_dy = 0;
	
    switch (Current_Step) {
        
// ------------------------------------------------------------
        // 0. 准备阶段
        // ------------------------------------------------------------
        case STEP_IDLE:
        {
            // --- 调试模式选择宏 ---
            // 0 = 正常进入比赛等待 (等待按键)
            // 1 = 底盘原地各种动作测试 (你原来的测试)
            // 2 = 灰度循迹测试 (新增)
			// 3 = 角度旋转测试 (当前测试目标！)
            #define CHASSIS_DEBUG_MODE 2
			
            #if CHASSIS_DEBUG_MODE == 1
                // === 你原来的底盘动作测试代码 (保持不变) ===
                static uint32_t debug_tick = 0;
                static uint8_t  is_debug_init = 0;
            
                if (is_debug_init == 0) {
                    debug_tick = HAL_GetTick();
                    is_debug_init = 1;
                }

                uint32_t t = HAL_GetTick() - debug_tick;

                if (t < 2000)      Mecanum_Controller_Move(0, 500, 0); 	//前
                else if (t < 4000) Mecanum_Controller_Move(0, -500, 0); //后
                else if (t < 6000) Mecanum_Controller_Move(-500, 0, 0); //右
                else if (t < 8000) Mecanum_Controller_Move(500, 0, 0); 	//左
                else if (t < 15000)Mecanum_Controller_Move(0, 0, 300); 	//顺
                else if (t < 22000)Mecanum_Controller_Move(0, 0, -300); //逆
                else Mecanum_Controller_Stop();

            #elif CHASSIS_DEBUG_MODE == 2
                // === 新增：灰度循迹测试模式 ===
                // 让小车以 300 的基础速度循迹 (建议第一次不要设太快，方便观察)
                App_Track_Follow_Line(1000); 
                // 注意：在测试模式下，它会一直卡在这里无限循环循迹。
                // 如果你想让它循迹一段时间后停下，可以自己加上类似上面的 tick 判断。

			#elif CHASSIS_DEBUG_MODE == 3
                // === 新增：全向移动测试 (边走边转，走正方形) ===
                static uint8_t test_step = 0;
                static uint8_t cmd_sent = 0;
                static uint32_t init_tick = 0;
                // 1. 上电先发呆 3 秒，等陀螺仪零偏校准完毕
                if (init_tick == 0) init_tick = HAL_GetTick();
                
                if (HAL_GetTick() - init_tick >= 3000) {
                    
                    if (test_step == 0) {
                        if (cmd_sent == 0) {
                            // 目标 1：向右走到 X=500, Y=0，同时车头左转到 90度
                            Motion_Go_To(-500, 0, 90); 
                            cmd_sent = 1;
                        }
                        if (Motion_Is_Arrived()) {
                            osDelay(2000); // 停 2 秒
                            test_step = 1;
                            cmd_sent = 0;
                        }
                    } 
                    else if (test_step == 1) {
                        if (cmd_sent == 0) {
                            // 目标 2：向前走到 X=500, Y=500，同时车头继续转到 180度
                            Motion_Go_To(-500, -500, 180); 
                            cmd_sent = 1;
                        }
                        if (Motion_Is_Arrived()) {
                            osDelay(2000); 
                            test_step = 2;
                            cmd_sent = 0;
                        }
                    }
                    else if (test_step == 2) {
                        if (cmd_sent == 0) {
                            // 目标 3：向左走到 X=0, Y=500，同时车头转到 -90度 (即270度)
                            Motion_Go_To(0, -500, -90); 
                            cmd_sent = 1;
                        }
                        if (Motion_Is_Arrived()) {
                            osDelay(2000); 
                            test_step = 3;
                            cmd_sent = 0;
                        }
                    }
                    else if (test_step == 3) {
                        if (cmd_sent == 0) {
                            // 目标 4：退回起点 X=0, Y=0，同时车头转回 0度
                            Motion_Go_To(0, 0, 0); 
                            cmd_sent = 1;
                        }
                        if (Motion_Is_Arrived()) {
                            osDelay(2000); 
                            test_step = 4;
                            cmd_sent = 0;
                        }
                    }
                    else {
                        Motion_Stop(); // 测完停车
                    }
                }
				
            #else
                // === 正常运行模式 (CHASSIS_DEBUG_MODE == 0) ===
                // 可以在这里复位舵机
                // Servo_Set_Angle(SERVO_LIFT, LIFT_HEIGHT_GROUND);
                GoTo(STEP_WAIT_START);
            #endif
        }
        break;

        case STEP_WAIT_START:
//            // 检测 PE0 低电平 (按键按下)
//            if (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_0) == GPIO_PIN_RESET) {
//                osDelay(50); // 消抖
//                if (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_0) == GPIO_PIN_RESET) {
                    GoTo(STEP_T1_GO_QR); // 出发！
//                }
//            }
            break;

        // ------------------------------------------------------------
        // 1. 任务一：扫码 (1+2+3)
        // ------------------------------------------------------------
        case STEP_T1_GO_QR:
            Motion_Go_To(P_T1_QR.x, P_T1_QR.y, P_T1_QR.angle);
            if (Motion_Is_Arrived()) {
                Vision_Send_Scan_QR(); // 假设有这个函数发指令给树莓派
                GoTo(STEP_T1_SCAN_QR);
            }
            break;

        case STEP_T1_SCAN_QR:
            if (Vision_Is_QR_Ready()) { // 假设扫码完成
                // 获取结果：Vision_Get_QR_Number() 返回 1,2,3...
                // 调用 app_config.h 声明的查表函数
                // Get_Task1_Sequence(Vision_Get_QR_Number(), Task1_List);
                
                // 模拟数据 (防止没有视觉时卡死，实测注释掉)
                Task1_List[0] = COLOR_RED; Task1_List[1] = COLOR_GREEN; 
                Task1_List[2] = COLOR_BLUE; Task1_List[3] = COLOR_RED; 
                Task1_List[4] = COLOR_GREEN;
                // 实战请用: Get_Task1_Sequence(Vision_Get_QR_Number(), Task1_List);
				 // Get_Task1_Sequence(Vision_Get_QR_Number(), Task1_List);
				 
				 // 去进货之前，先进入准备状态
                GoTo(STEP_T1_PREPARE_PICKUP);
            }
            else if (Is_Timeout(3000)) {
                // 超时重试
                Vision_Send_Scan_QR();
                Step_Start_Tick = HAL_GetTick();
            }
            break;

        // ------------------------------------------------------------
        // 2. 任务一：进货 (一次吃5个)
        // ------------------------------------------------------------
		// 步骤A: 初始化
        case STEP_T1_PREPARE_PICKUP:
            Idx_Pickup = 0; // 从第0个开始
            GoTo(STEP_T1_GO_PICKUP_NODE);
            break;

        // 步骤B: 走到第 Idx_Pickup 个点
        case STEP_T1_GO_PICKUP_NODE:
            Motion_Go_To(P_T1_PICKUP_NODES[Idx_Pickup].x, 
                         P_T1_PICKUP_NODES[Idx_Pickup].y, 
                         P_T1_PICKUP_NODES[Idx_Pickup].angle);
                         
            if (Motion_Is_Arrived()) {
                osDelay(200); // 稍微停稳一点再吸
                GoTo(STEP_T1_EATING_NODE);
            }
            break;

        // 步骤C: 执行吸取动作
        case STEP_T1_EATING_NODE:
            // 吃 1 个
            Mech_Action_Inbound(); 
            osDelay(300); // 动作间隙
            GoTo(STEP_T1_NEXT_PICKUP);
            break;

        // 步骤D: 循环判断
        case STEP_T1_NEXT_PICKUP:
            Idx_Pickup++; // 索引+1
            
            if (Idx_Pickup >= 5) {
                // 吃够5个了，准备去放置
                Idx_Place = 0; 
                GoTo(STEP_T1_GO_PLACE);
            } else {
                // 没吃够，去下一个点
                GoTo(STEP_T1_GO_PICKUP_NODE);
            }
            break;
			
        // ------------------------------------------------------------
        // 3. 任务一：放置 (5个圆环)
        // ------------------------------------------------------------
		case STEP_T1_GO_PLACE:
        { 
            // 1. 发送底盘运动指令
            Motion_Go_To(P_T1_PLACE[Idx_Place].x, 
                         P_T1_PLACE[Idx_Place].y, 
                         P_T1_PLACE[Idx_Place].angle);
            
            // 【修正逻辑】查表获取这一站该放的“逻辑颜色”
            // Idx_Place=0(A点) -> 查Seq[0]=1 -> 取List[1](B颜色)
            uint8_t logical_index = Task1_Sequence[Idx_Place];
            BlockColor_e next_color = Task1_List[logical_index];
            
            // 2. 边跑边转盘 (现在 app_mechanism.c 里有这个函数了)
            Mech_Turntable_Prepare(next_color); 
            
            if (Motion_Is_Arrived()) {
                osDelay(200); 
                Vision_Send_Find_Ring(); 
                GoTo(STEP_T1_ALIGN);
            }
        }
        break;

        case STEP_T1_ALIGN:
            // ... (视觉对准逻辑保持不变，确保精准对齐) ...
            if (Vision_Get_Ring_Delta(&v_dx, &v_dy)) { 
                if (abs((int)v_dx) < 5 && abs((int)v_dy) < 5) {
                    Motion_Move_OpenLoop(0, 0); // 停车
                    GoTo(STEP_T1_ACTION);
                } 
                else {
                    Motion_Adjust(v_dx, v_dy); 
                    osDelay(100); 
                    Vision_Send_Find_Ring(); 
                }
            }
            else if (Is_Timeout(2000)) {
                GoTo(STEP_T1_ACTION);
            }
            break;

			case STEP_T1_ACTION:
            {
                // 【修正逻辑】再次确认颜色 (和上面一样的查表逻辑)
                uint8_t logical_index = Task1_Sequence[Idx_Place];
                BlockColor_e target = Task1_List[logical_index];
                
                // 执行出货
                Mech_Action_Outbound_Ground(target, 100); 
                
                GoTo(STEP_T1_NEXT);
            }
            break;

        case STEP_T1_NEXT:
            Idx_Place++; // 索引+1，准备去下一个圆环
            
            if (Idx_Place >= 5) {
                // 5个都放完了，去任务二
                GoTo(STEP_T2_GO_QR);
            } else {
                // 还有圆环没放，循环回到 STEP_T1_GO_PLACE
                // 注意：一回到 GO_PLACE，它就会自动读取 Idx_Place 对应的颜色并开始预转动
                GoTo(STEP_T1_GO_PLACE);
            }
            break;

        // ------------------------------------------------------------
        // 4. 任务二：扫码 + 进货
        // ------------------------------------------------------------
        case STEP_T2_GO_QR:
            Motion_Go_To(P_T2_QR.x, P_T2_QR.y, P_T2_QR.angle);
            if (Motion_Is_Arrived()) {
                Vision_Send_Scan_QR(); 
                GoTo(STEP_T2_SCAN_QR);
            }
            break;

		case STEP_T2_SCAN_QR:
            if (Vision_Is_QR_Ready()) {
                // 假设 Vision_Get_QR_String() 返回二维码结果
                // 这里你需要根据实际二维码协议解析。
                // 举例：如果二维码是 "123" 代表 A, B, C
//                Get_Task2_Sequence(Vision_Get_QR_Number(), Task2_List);
                // --- 模拟解析过程 (请替换为你的真实解析代码) ---
                // 假设二维码告诉我们要按 C -> A -> B 的顺序去捡
                T2_Pickup_Queue[0] = BLOCK_C; 
                T2_Pickup_Queue[1] = BLOCK_A;
                T2_Pickup_Queue[2] = BLOCK_B;
                
                GoTo(STEP_T2_GO_PICKUP);
            }
            else if (Is_Timeout(3000)) { 
                Vision_Send_Scan_QR(); 
                Step_Start_Tick = HAL_GetTick();
            }
            break;
            
        case STEP_T2_GO_PICKUP:
            Motion_Go_To(P_T2_PICKUP.x, P_T2_PICKUP.y, P_T2_PICKUP.angle);
            if (Motion_Is_Arrived()) {
                GoTo(STEP_T2_EATING);
            }
            break;
            
		case STEP_T2_EATING:
            // 进货 3 个
            for(int i=0; i<3; i++) {
                // 从队列里取出当前这一口吃的是什么 (A/B/C)
                BlockColor_e current_id = T2_Pickup_Queue[i];
                
                // 【注意】这里需要调用带ID参数的进货函数
                // 你需要在 app_mechanism.c 里实现这个函数 (见后文)
                Mech_Action_Inbound_With_ID(current_id);
                
                osDelay(500);
            }
            Idx_Podium = 0;
            GoTo(STEP_T2_GO_PODIUM);
            break;

        // ------------------------------------------------------------
        // 5. 任务二：领奖台出货 
        // ------------------------------------------------------------
		case STEP_T2_GO_PODIUM:
            Motion_Go_To(P_T2_PODIUM[Idx_Podium].x, P_T2_PODIUM[Idx_Podium].y, P_T2_PODIUM[Idx_Podium].angle);
            if (Motion_Is_Arrived()) {
                osDelay(300); 
                Vision_Send_Find_Ring(); // 请求视觉
                GoTo(STEP_T2_ALIGN);     // 进入对准
            }
            break;

        case STEP_T2_ALIGN:
             if (Vision_Get_Ring_Delta(&v_dx, &v_dy)) {
                if (abs((int)v_dx) < 10 && abs((int)v_dy) < 10) {
                    Motion_Move_OpenLoop(0, 0); 
                    GoTo(STEP_T2_ACTION);       
                }
                else {
                    Motion_Adjust(v_dx, v_dy); 
                    osDelay(100); 
                    Vision_Send_Find_Ring(); 
                }
            }
            else if (Is_Timeout(3000)) {
                 GoTo(STEP_T2_ACTION);
            }
            break;

		case STEP_T2_ACTION:
            {
                BlockColor_e target = BLOCK_NONE;

                // --- 强制指定出货顺序: 冠(0)->B, 亚(1)->A, 季(2)->C ---
                if (Idx_Podium == 0)      target = BLOCK_B; // 第1站放 B
                else if (Idx_Podium == 1) target = BLOCK_A; // 第2站放 A
                else if (Idx_Podium == 2) target = BLOCK_C; // 第3站放 C
                
                // 设定高度
                int height = (Idx_Podium == 0) ? LIFT_HEIGHT_HIGH : 
                             (Idx_Podium == 1) ? LIFT_HEIGHT_MID : LIFT_HEIGHT_LOW;
                
                // 执行出货
                // 这个函数会自动去槽位里找 target 在哪里
                Mech_Action_Outbound_High(target, height, 100);
                
                GoTo(STEP_T2_NEXT);
            }
            break;
            
        case STEP_T2_NEXT:
            Idx_Podium++;
            if (Idx_Podium >= 3) GoTo(STEP_HOME);
            else GoTo(STEP_T2_GO_PODIUM);
            break;

        case STEP_HOME:
            Motion_Go_To(P_HOME.x, P_HOME.y, P_HOME.angle);
            if (Motion_Is_Arrived()) GoTo(STEP_FINISH);
            break;

        case STEP_FINISH:
            Motion_Stop(); // 彻底停车
            break;
            
        default: GoTo(STEP_IDLE); 
		break;
    }
}

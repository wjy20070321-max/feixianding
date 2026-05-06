#ifndef __APP_MECHANISM_H
#define __APP_MECHANISM_H

#include "stdint.h"
#include "app_config.h"

// --- 函数接口声明  ---

// 动作：进货 (自动吃 + 记账 + 换下一个槽)
void Mech_Action_Inbound(void);

// 动作：地面出货 (任务一)
// 参数：target_color=要吐什么颜色, push_mm=顶多深
void Mech_Action_Outbound_Ground(BlockColor_e target_color, int push_mm);

// 动作：高空出货 (任务二)
// 参数：height_pwm=举多高
void Mech_Action_Outbound_High(BlockColor_e target_color, int height_pwm, int push_mm);
void Mech_Action_Inbound_With_ID(BlockColor_e id);
void Mech_Turntable_Prepare(BlockColor_e target_color);

// 辅助：查找颜色在哪个槽
int Find_Slot_By_Color(BlockColor_e target_color);

#endif

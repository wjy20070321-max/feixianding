#ifndef __APP_LOGIC_H
#define __APP_LOGIC_H

#include "main.h" 

// 逻辑主循环
// 请在 freertos.c 的 StartDefaultTask 任务死循环中调用: Logic_Run();
void Logic_Run(void);

#endif

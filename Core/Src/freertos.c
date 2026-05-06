/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    freertos.c
 * @brief   File for FreeRTOS initialization
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "app_logic.h"  
#include "bsp_oled.h"
#include "bsp_gyro.h" 
#include "app_vision.h"    // 添加这一行
#include <string.h>        // 添加这一行
#include <stdio.h> 
#include "app_motion.h"
#include "app_mechanism.h" // (可选，如果以后要在别的地方用)
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
/* USER CODE END Variables */
/* Definitions for Task_Logic */
osThreadId_t Task_LogicHandle;
const osThreadAttr_t Task_Logic_attributes = {
  .name = "Task_Logic",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for Task_Motion */
osThreadId_t Task_MotionHandle;
const osThreadAttr_t Task_Motion_attributes = {
  .name = "Task_Motion",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for Task_Vision */
osThreadId_t Task_VisionHandle;
const osThreadAttr_t Task_Vision_attributes = {
  .name = "Task_Vision",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for Task_Mechanism */
osThreadId_t Task_MechanismHandle;
const osThreadAttr_t Task_Mechanism_attributes = {
  .name = "Task_Mechanism",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
/* USER CODE END FunctionPrototypes */

void StartTaskLogic(void *argument);
void StartTaskMotion(void *argument);
void StartTask03(void *argument);
void StartTask04(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of Task_Logic */
  Task_LogicHandle = osThreadNew(StartTaskLogic, NULL, &Task_Logic_attributes);

  /* creation of Task_Motion */
  Task_MotionHandle = osThreadNew(StartTaskMotion, NULL, &Task_Motion_attributes);

  /* creation of Task_Vision */
  Task_VisionHandle = osThreadNew(StartTask03, NULL, &Task_Vision_attributes);

  /* creation of Task_Mechanism */
  Task_MechanismHandle = osThreadNew(StartTask04, NULL, &Task_Mechanism_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartTaskLogic */
/**
  * @brief  Function implementing the Task_Logic thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartTaskLogic */
void StartTaskLogic(void *argument)
{
  /* USER CODE BEGIN StartTaskLogic */
  /* Infinite loop */
  for(;;)
  {
    // 2. 运行逻辑状态机
    Logic_Run();
    
    // 3. 必须加延时！
    // 10ms 意味着状态机每秒运行 100 次，对于机器人控制足够了。
    // 如果不加这个，低优先级的任务（如IDLE任务）就饿死了，系统会卡顿。
    osDelay(2);
  }
  /* USER CODE END StartTaskLogic */
}

/* USER CODE BEGIN Header_StartTaskMotion */
/**
* @brief Function implementing the Task_Motion thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskMotion */
void StartTaskMotion(void *argument)
{
  /* USER CODE BEGIN StartTaskMotion */
  /* Infinite loop */
	// 2. 直接调用你写好的入口函数！
  // 注意：Task_Motion_Entry 内部自带 while(1) 死循环，所以会直接接管这个线程
  Task_Motion_Entry();
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartTaskMotion */
}

/* USER CODE BEGIN Header_StartTask03 */
/**
* @brief Function implementing the Task_Vision thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask03 */
void StartTask03(void *argument)
{
  /* USER CODE BEGIN StartTask03 */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartTask03 */
}

/* USER CODE BEGIN Header_StartTask04 */
/**
* @brief Function implementing the Task_Mechanism thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask04 */
void StartTask04(void *argument)
{
  /* USER CODE BEGIN StartTask04 */
  BSP_Gyro_Init(); // 开启中断接收（不再是DMA）
  osDelay(500);
  Gyro_Set_Zero();
  
  volatile float current_angle = 0.0f;
  for(;;)
  {
    // 删除DMA解析函数，中断自动接收+处理
    current_angle = Gyro_Get_Angle(); // 直接读解析后的角度
    
    if(current_angle > 180.0f || current_angle < -180.0f) {
        current_angle = 0.0f;
    }
    osDelay(10); // 降低轮询频率，不占用CPU
  }
  /* USER CODE END StartTask04 */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
/* USER CODE END Application */


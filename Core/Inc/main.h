/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define M3_DIR_Pin GPIO_PIN_4
#define M3_DIR_GPIO_Port GPIOA
#define M3_ENA_Pin GPIO_PIN_6
#define M3_ENA_GPIO_Port GPIOA
#define M2_ENA_Pin GPIO_PIN_4
#define M2_ENA_GPIO_Port GPIOC
#define M2_DIR_Pin GPIO_PIN_5
#define M2_DIR_GPIO_Port GPIOC
#define TRACK_CH1_Pin GPIO_PIN_11
#define TRACK_CH1_GPIO_Port GPIOF
#define TRACK_CH2_Pin GPIO_PIN_13
#define TRACK_CH2_GPIO_Port GPIOF
#define TRACK_CH3_Pin GPIO_PIN_15
#define TRACK_CH3_GPIO_Port GPIOF
#define TRACK_CH4_Pin GPIO_PIN_1
#define TRACK_CH4_GPIO_Port GPIOG
#define TRACK_CH5_Pin GPIO_PIN_8
#define TRACK_CH5_GPIO_Port GPIOE
#define TRACK_CH6_Pin GPIO_PIN_10
#define TRACK_CH6_GPIO_Port GPIOE
#define TRACK_CH7_Pin GPIO_PIN_12
#define TRACK_CH7_GPIO_Port GPIOE
#define TRACK_CH8_Pin GPIO_PIN_14
#define TRACK_CH8_GPIO_Port GPIOE
#define M1_DIR_Pin GPIO_PIN_10
#define M1_DIR_GPIO_Port GPIOD
#define M1_ENA_Pin GPIO_PIN_11
#define M1_ENA_GPIO_Port GPIOD
#define M4_DIR_Pin GPIO_PIN_1
#define M4_DIR_GPIO_Port GPIOD
#define M4_ENA_Pin GPIO_PIN_3
#define M4_ENA_GPIO_Port GPIOD

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

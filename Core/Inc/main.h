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
#define ELEV_A_FLOOR_G_LED_Pin GPIO_PIN_0
#define ELEV_A_FLOOR_G_LED_GPIO_Port GPIOC
#define ELEV_A_FLOOR_1_LED_Pin GPIO_PIN_1
#define ELEV_A_FLOOR_1_LED_GPIO_Port GPIOC
#define ELEV_A_FLOOR_2_LED_Pin GPIO_PIN_2
#define ELEV_A_FLOOR_2_LED_GPIO_Port GPIOC
#define ELEV_A_FLOOR_3_LED_Pin GPIO_PIN_3
#define ELEV_A_FLOOR_3_LED_GPIO_Port GPIOC
#define ELEV_A_CABIN_G_BTN_Pin GPIO_PIN_0
#define ELEV_A_CABIN_G_BTN_GPIO_Port GPIOA
#define ELEV_A_CABIN_F1_BTN_Pin GPIO_PIN_1
#define ELEV_A_CABIN_F1_BTN_GPIO_Port GPIOA
#define ELEV_A_CABIN_F2_BTN_Pin GPIO_PIN_4
#define ELEV_A_CABIN_F2_BTN_GPIO_Port GPIOA
#define ELEV_A_CABIN_F3_BTN_Pin GPIO_PIN_6
#define ELEV_A_CABIN_F3_BTN_GPIO_Port GPIOA
#define ELEV_B_CABIN_G_BTN_Pin GPIO_PIN_7
#define ELEV_B_CABIN_G_BTN_GPIO_Port GPIOA
#define ELEV_A_MOVING_UP_LED_Pin GPIO_PIN_4
#define ELEV_A_MOVING_UP_LED_GPIO_Port GPIOC
#define ELEV_A_MOVING_DOWN_LED_Pin GPIO_PIN_5
#define ELEV_A_MOVING_DOWN_LED_GPIO_Port GPIOC
#define ELEV_B_FLOOR_G_LED_Pin GPIO_PIN_0
#define ELEV_B_FLOOR_G_LED_GPIO_Port GPIOB
#define ELEV_B_FLOOR_1_LED_Pin GPIO_PIN_1
#define ELEV_B_FLOOR_1_LED_GPIO_Port GPIOB
#define ELEV_B_FLOOR_2_LED_Pin GPIO_PIN_2
#define ELEV_B_FLOOR_2_LED_GPIO_Port GPIOB
#define ELEV_A_DOOR_OPEN_LED_Pin GPIO_PIN_6
#define ELEV_A_DOOR_OPEN_LED_GPIO_Port GPIOC
#define ELEV_A_DOOR_CLOSED_LED_Pin GPIO_PIN_7
#define ELEV_A_DOOR_CLOSED_LED_GPIO_Port GPIOC
#define HALL_G_UP_BTN_Pin GPIO_PIN_8
#define HALL_G_UP_BTN_GPIO_Port GPIOC
#define HALL_F1_UP_BTN_Pin GPIO_PIN_9
#define HALL_F1_UP_BTN_GPIO_Port GPIOC
#define ELEV_B_CABIN_F1_BTN_Pin GPIO_PIN_8
#define ELEV_B_CABIN_F1_BTN_GPIO_Port GPIOA
#define ELEV_B_CABIN_F2_BTN_Pin GPIO_PIN_9
#define ELEV_B_CABIN_F2_BTN_GPIO_Port GPIOA
#define ELEV_B_CABIN_F3_BTN_Pin GPIO_PIN_10
#define ELEV_B_CABIN_F3_BTN_GPIO_Port GPIOA
#define HALL_F1_DOWN_BTN_Pin GPIO_PIN_10
#define HALL_F1_DOWN_BTN_GPIO_Port GPIOC
#define HALL_F2_UP_BTN_Pin GPIO_PIN_11
#define HALL_F2_UP_BTN_GPIO_Port GPIOC
#define HALL_F2_DOWN_BTN_Pin GPIO_PIN_12
#define HALL_F2_DOWN_BTN_GPIO_Port GPIOC
#define ELEV_B_FLOOR_3_LED_Pin GPIO_PIN_4
#define ELEV_B_FLOOR_3_LED_GPIO_Port GPIOB
#define ELEV_B_MOVING_UP_LED_Pin GPIO_PIN_5
#define ELEV_B_MOVING_UP_LED_GPIO_Port GPIOB
#define ELEV_B_MOVING_DOWN_LED_Pin GPIO_PIN_6
#define ELEV_B_MOVING_DOWN_LED_GPIO_Port GPIOB
#define ELEV_B_DOOR_OPEN_LED_Pin GPIO_PIN_7
#define ELEV_B_DOOR_OPEN_LED_GPIO_Port GPIOB
#define ELEV_B_DOOR_CLOSED_LED_Pin GPIO_PIN_8
#define ELEV_B_DOOR_CLOSED_LED_GPIO_Port GPIOB
#define HALL_F3_DOWN_BTN_Pin GPIO_PIN_9
#define HALL_F3_DOWN_BTN_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

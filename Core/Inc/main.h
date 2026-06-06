#ifndef __MAIN_H
#define __MAIN_H

#include "stm32f1xx_hal.h"

/* Motor direction pins */
#define LEFT_DIR1_PIN       GPIO_PIN_0
#define LEFT_DIR1_PORT      GPIOA
#define LEFT_DIR2_PIN       GPIO_PIN_1
#define LEFT_DIR2_PORT      GPIOA
#define RIGHT_DIR1_PIN      GPIO_PIN_12
#define RIGHT_DIR1_PORT     GPIOB
#define RIGHT_DIR2_PIN      GPIO_PIN_13
#define RIGHT_DIR2_PORT     GPIOB

/* Status LED */
#define LED_PIN             GPIO_PIN_13
#define LED_PORT            GPIOC

extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim4;
extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart3;

void Error_Handler(void);

#endif

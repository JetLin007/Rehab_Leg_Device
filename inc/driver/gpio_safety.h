/**
 * @file gpio_safety.h
 * @brief 安全相关 GPIO 引脚定义 (零警告版)
 */

#ifndef __GPIO_SAFETY_H
#define __GPIO_SAFETY_H

#include "stm32f4xx_hal.h"

/*--------------------------- 急停 (PF6) ---------------------------*/
#define EMERGENCY_GPIO_PORT         GPIOF
#define EMERGENCY_GPIO_PIN          GPIO_PIN_6
#define EMERGENCY_GPIO_CLK_EN()     __HAL_RCC_GPIOF_CLK_ENABLE()
#define EMERGENCY_IS_TRIGGERED()    (HAL_GPIO_ReadPin(EMERGENCY_GPIO_PORT, EMERGENCY_GPIO_PIN) == GPIO_PIN_RESET)

/*--------------------------- 左限位 (PF7) ---------------------------*/
#define LIMIT_LEFT_GPIO_PORT        GPIOF
#define LIMIT_LEFT_GPIO_PIN         GPIO_PIN_7
#define LIMIT_LEFT_GPIO_CLK_EN()    __HAL_RCC_GPIOF_CLK_ENABLE()
#define LIMIT_LEFT_IS_TRIGGERED()   (HAL_GPIO_ReadPin(LIMIT_LEFT_GPIO_PORT, LIMIT_LEFT_GPIO_PIN) == GPIO_PIN_RESET)

/*--------------------------- 右限位 (PF8) ---------------------------*/
#define LIMIT_RIGHT_GPIO_PORT       GPIOF
#define LIMIT_RIGHT_GPIO_PIN        GPIO_PIN_8
#define LIMIT_RIGHT_GPIO_CLK_EN()   __HAL_RCC_GPIOF_CLK_ENABLE()
#define LIMIT_RIGHT_IS_TRIGGERED()  (HAL_GPIO_ReadPin(LIMIT_RIGHT_GPIO_PORT, LIMIT_RIGHT_GPIO_PIN) == GPIO_PIN_RESET)

#endif /* __GPIO_SAFETY_H */
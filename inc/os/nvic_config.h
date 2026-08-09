/**
 * @file nvic_config.h
 * @brief NVIC 中断优先级配置
 */

#ifndef __NVIC_CONFIG_H
#define __NVIC_CONFIG_H

#include "stm32f4xx_hal.h"

/**
 * @brief 配置所有中断优先级
 * @note  优先级分组: 4位抢占, 0位子优先级
 *        在 main() 中调用，覆盖 CubeMX 默认值
 */
void System_NVIC_Config(void);

#endif /* __NVIC_CONFIG_H */
/**
 * @file nvic_config.c
 * @brief NVIC 中断优先级配置实现
 */

#include "nvic_config.h"

void System_NVIC_Config(void)
{
    /* 优先级分组: 4位抢占, 0位子优先级 */
    HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

    /* ===== 高优先级 (实时性要求高) ===== */
    /* 以太网中断 */
    HAL_NVIC_SetPriority(ETH_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(ETH_IRQn);

    /* USART3 RX DMA (RS485 通信) */
    HAL_NVIC_SetPriority(DMA1_Stream1_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(DMA1_Stream1_IRQn);

    /* ===== 中等优先级 ===== */
    /* USART3 (RS485) */
    HAL_NVIC_SetPriority(USART3_IRQn, 3, 0);
    HAL_NVIC_EnableIRQ(USART3_IRQn);

    /* USART2 (调试串口) */
    HAL_NVIC_SetPriority(USART2_IRQn, 4, 0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);

    /* DMA1_Stream3 (备用) */
    HAL_NVIC_SetPriority(DMA1_Stream3_IRQn, 4, 0);
    HAL_NVIC_EnableIRQ(DMA1_Stream3_IRQn);

    /* ===== 低优先级 ===== */
    /* USB_OTG_FS (保留) */
    HAL_NVIC_SetPriority(OTG_FS_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(OTG_FS_IRQn);
}
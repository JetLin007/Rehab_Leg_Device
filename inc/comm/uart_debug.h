/**
 * @file uart_debug.h
 * @brief 调试串口头文件
 */

#ifndef __UART_DEBUG_H
#define __UART_DEBUG_H

#include "stm32f4xx_hal.h"
#include "common.h"

/* ===== 调试串口使用 USART2 (PA2/PA3) ===== */
#define DEBUG_USART             USART2
#define DEBUG_USART_IRQn        USART2_IRQn
#define DEBUG_USART_IRQHandler  USART2_IRQHandler
#define DEBUG_USART_CLK_EN()    __HAL_RCC_USART2_CLK_ENABLE()

#define DEBUG_TX_GPIO_PORT      GPIOA
#define DEBUG_TX_GPIO_PIN       GPIO_PIN_2
#define DEBUG_RX_GPIO_PORT      GPIOA
#define DEBUG_RX_GPIO_PIN       GPIO_PIN_3
#define DEBUG_GPIO_AF           GPIO_AF7_USART2
#define DEBUG_GPIO_CLK_EN()     __HAL_RCC_GPIOA_CLK_ENABLE()

/*--------------------------- 函数声明 ---------------------------*/

/**
 * @brief 初始化调试串口 (USART1, 115200)
 */
void Debug_UART_Init(void);

/**
 * @brief 调试打印 (带时间戳)
 * @param format printf格式字符串
 * @param ... 可变参数
 */
void Debug_Printf(const char *format, ...);

/**
 * @brief 以HEX格式打印数据
 * @param title 标题
 * @param data 数据指针
 * @param len 数据长度
 */
void Debug_PrintHex(const char *title, uint8_t *data, uint16_t len);

/**
 * @brief 获取调试串口接收到的命令
 * @param buffer 输出缓冲区
 * @param max_len 最大长度
 * @return 实际接收长度, 0表示无新命令
 */
uint16_t Debug_GetCommand(uint8_t *buffer, uint16_t max_len);

#endif /* __UART_DEBUG_H */
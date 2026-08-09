/**
 * @file rs485_driver.h
 * @brief RS485 硬件驱动头文件
 */

#ifndef __RS485_DRIVER_H
#define __RS485_DRIVER_H

#include "common.h"
#include "stm32f4xx_hal.h"   // 提供 UART_HandleTypeDef 类型
#include "common.h"

/*--------------------------- 引脚控制宏 ---------------------------*/

#define RS485_RE_GPIO_PORT      GPIOG
#define RS485_RE_GPIO_PIN       GPIO_PIN_8

#define RS485_RE_HIGH()         HAL_GPIO_WritePin(RS485_RE_GPIO_PORT, RS485_RE_GPIO_PIN, GPIO_PIN_SET)
#define RS485_RE_LOW()          HAL_GPIO_WritePin(RS485_RE_GPIO_PORT, RS485_RE_GPIO_PIN, GPIO_PIN_RESET)

/*--------------------------- 函数声明 ---------------------------*/

/**
 * @brief 初始化RS485硬件 (USART3 + GPIO控制)
 */
void RS485_Init(void);

/**
 * @brief 通过RS485发送数据
 * @param data 数据缓冲区指针
 * @param len 数据长度 (字节)
 * @return HAL_OK / HAL_ERROR / HAL_TIMEOUT
 */
HAL_StatusTypeDef RS485_Transmit(uint8_t *data, uint16_t len);

/**
 * @brief 通过RS485接收数据 (非阻塞)
 * @param data 接收缓冲区指针
 * @param max_len 最大接收长度
 * @return 实际接收字节数
 */
uint16_t RS485_Receive(uint8_t *data, uint16_t max_len);

/**
 * @brief 发送并等待响应 (完整事务)
 * @param tx_data 发送数据
 * @param tx_len 发送长度
 * @param rx_data 接收缓冲
 * @param rx_max_len 最大接收长度
 * @param timeout_ms 超时时间
 * @return 实际接收字节数, 0表示超时或失败
 */
uint16_t RS485_Transceive(uint8_t *tx_data, uint16_t tx_len,
                          uint8_t *rx_data, uint16_t rx_max_len,
                          uint32_t timeout_ms);

/**
 * @brief 获取RS485接收DMA中剩余数据计数
 * @return 未读取字节数
 */
uint16_t RS485_GetRxCount(void);

/**
 * @brief 清空RS485接收缓冲区
 */
void RS485_ClearRxBuffer(void);

#endif /* __RS485_DRIVER_H */
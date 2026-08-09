/**
 * @file rs485_driver.c
 * @brief RS485 硬件驱动实现
 */

#include "rs485_driver.h"
#include "stm32f4xx_hal_dma.h"
#include "stm32f4xx_hal.h"
#include <string.h>

/* 外部USART3句柄 (由CubeMX生成) */
extern UART_HandleTypeDef huart3;
extern DMA_HandleTypeDef hdma_usart3_rx;

/* 接收环形缓冲区 */
#define RS485_RX_BUF_SIZE      256
static uint8_t g_rs485_rx_buf[RS485_RX_BUF_SIZE];
static volatile uint16_t g_rs485_rx_head = 0;
static volatile uint16_t g_rs485_rx_tail = 0;

/*---------------------------------------------------------------------------
 * 初始化
 *---------------------------------------------------------------------------*/

void RS485_Init(void)
{
    /* 1. 设置RS485_RE引脚为输出 (PG8) */
    GPIO_InitTypeDef gpio_init = {0};
    gpio_init.Pin = RS485_RE_GPIO_PIN;
    gpio_init.Mode = GPIO_MODE_OUTPUT_PP;
    gpio_init.Pull = GPIO_PULLUP;
    gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(RS485_RE_GPIO_PORT, &gpio_init);

    /* 2. 默认设置为接收模式 */
    RS485_RE_LOW();

    /* 3. USART3已由CubeMX初始化, 启动DMA接收 */
    HAL_UART_Receive_DMA(&huart3, g_rs485_rx_buf, RS485_RX_BUF_SIZE);

    /* 4. 清空环形缓冲区指针 */
    g_rs485_rx_head = 0;
    g_rs485_rx_tail = 0;
}

/*---------------------------------------------------------------------------
 * 数据收发
 *---------------------------------------------------------------------------*/

HAL_StatusTypeDef RS485_Transmit(uint8_t *data, uint16_t len)
{
    if (len == 0 || data == NULL) return HAL_ERROR;

    /* 切换到发送模式 */
    RS485_RE_HIGH();
    HAL_Delay(1);  /* 确保收发切换稳定 */

    /* 发送数据 (阻塞模式) */
    HAL_StatusTypeDef ret = HAL_UART_Transmit(&huart3, data, len, RS485_TIMEOUT_MS);

    /* 等待发送完成 */
    while (__HAL_UART_GET_FLAG(&huart3, UART_FLAG_TC) == RESET);

    /* 切回接收模式 */
    RS485_RE_LOW();
    HAL_Delay(1);  /* 确保收发切换稳定 */

    return ret;
}

uint16_t RS485_Receive(uint8_t *data, uint16_t max_len)
{
    uint16_t i = 0;
    uint16_t available = 0;

    /* 计算环形缓冲区中有效数据数量 */
    if (g_rs485_rx_head >= g_rs485_rx_tail) {
        available = g_rs485_rx_head - g_rs485_rx_tail;
    } else {
        available = RS485_RX_BUF_SIZE - g_rs485_rx_tail + g_rs485_rx_head;
    }

    if (available == 0 || data == NULL) return 0;

    /* 拷贝数据 */
    uint16_t count = (available > max_len) ? max_len : available;
    for (i = 0; i < count; i++) {
        data[i] = g_rs485_rx_buf[g_rs485_rx_tail];
        g_rs485_rx_tail = (g_rs485_rx_tail + 1) % RS485_RX_BUF_SIZE;
    }

    return count;
}

uint16_t RS485_Transceive(uint8_t *tx_data, uint16_t tx_len,
                          uint8_t *rx_data, uint16_t rx_max_len,
                          uint32_t timeout_ms)
{
    uint32_t start_tick = HAL_GetTick();

    /* 清空接收缓冲区 */
    RS485_ClearRxBuffer();

    /* 发送数据 */
    if (RS485_Transmit(tx_data, tx_len) != HAL_OK) {
        return 0;
    }

    /* 等待响应 (轮询读取) */
    while ((HAL_GetTick() - start_tick) < timeout_ms) {
        uint16_t rx_len = RS485_Receive(rx_data, rx_max_len);
        if (rx_len > 0) {
            return rx_len;
        }
        HAL_Delay(1);
    }

    return 0;  /* 超时 */
}

/*---------------------------------------------------------------------------
 * 辅助函数
 *---------------------------------------------------------------------------*/

uint16_t RS485_GetRxCount(void)
{
    uint16_t available;
    if (g_rs485_rx_head >= g_rs485_rx_tail) {
        available = g_rs485_rx_head - g_rs485_rx_tail;
    } else {
        available = RS485_RX_BUF_SIZE - g_rs485_rx_tail + g_rs485_rx_head;
    }
    return available;
}

void RS485_ClearRxBuffer(void)
{
    g_rs485_rx_head = 0;
    g_rs485_rx_tail = 0;
    __HAL_DMA_CLEAR_FLAG(&hdma_usart3_rx, DMA_FLAG_TCIF1_5);
    __HAL_DMA_CLEAR_FLAG(&hdma_usart3_rx, DMA_FLAG_HTIF1_5);
}

/*---------------------------------------------------------------------------
 * DMA接收完成回调 (由HAL库调用)
 *---------------------------------------------------------------------------*/

// void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
// {
//     if (huart->Instance == USART3) {
//         /* DMA接收完成时的回调，实际数据已存入环形缓冲区 */
//         /* 在这里可以处理数据，或设置标志 */
//         /* 由于使用DMA循环模式，数据会自动覆盖，需要立即读取 */
//     }
// }

/* 串口空闲中断回调 (检测一帧数据接收完毕) */
void USART3_IRQHandler_Callback(void)
{
    if (__HAL_UART_GET_FLAG(&huart3, UART_FLAG_IDLE) != RESET) {
        __HAL_UART_CLEAR_IDLEFLAG(&huart3);

        /* 数据帧接收完成，更新head指针 */
        /* 注意: DMA循环模式下，需要计算当前接收位置 */
        g_rs485_rx_head = RS485_RX_BUF_SIZE - __HAL_DMA_GET_COUNTER(&hdma_usart3_rx);
    }
}
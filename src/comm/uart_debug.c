/**
 * @file uart_debug.c
 * @brief 调试串口实现 (USART2, 115200)
 */

#include "uart_debug.h"
#include "stm32f4xx_hal.h"
#include <string.h>
#include <stdarg.h>
#include <stdio.h>

/* ===== 外部 USART2 句柄（由 CubeMX 在 main.c 中定义） ===== */
extern UART_HandleTypeDef huart2;

static UART_HandleTypeDef *g_huart = &huart2;
static uint8_t g_rx_buffer[128];
static volatile uint16_t g_rx_len = 0;
static volatile uint8_t g_rx_ready = 0;

/* ===== 初始化 ===== */
void Debug_UART_Init(void)
{
    GPIO_InitTypeDef gpio_init = {0};

    DEBUG_GPIO_CLK_EN();
    DEBUG_USART_CLK_EN();

    /* PA2 - TX */
    gpio_init.Pin = DEBUG_TX_GPIO_PIN;
    gpio_init.Mode = GPIO_MODE_AF_PP;
    gpio_init.Pull = GPIO_PULLUP;
    gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio_init.Alternate = DEBUG_GPIO_AF;
    HAL_GPIO_Init(DEBUG_TX_GPIO_PORT, &gpio_init);

    /* PA3 - RX */
    gpio_init.Pin = DEBUG_RX_GPIO_PIN;
    gpio_init.Alternate = DEBUG_GPIO_AF;
    HAL_GPIO_Init(DEBUG_RX_GPIO_PORT, &gpio_init);

    /* USART2 配置 */
    g_huart->Instance = DEBUG_USART;
    g_huart->Init.BaudRate = DEBUG_BAUDRATE;
    g_huart->Init.WordLength = UART_WORDLENGTH_8B;
    g_huart->Init.StopBits = UART_STOPBITS_1;
    g_huart->Init.Parity = UART_PARITY_NONE;
    g_huart->Init.HwFlowCtl = UART_HWCONTROL_NONE;
    g_huart->Init.Mode = UART_MODE_TX_RX;
    HAL_UART_Init(g_huart);

    /* 开启接收中断（非 DMA 模式，简单可靠） */
    __HAL_UART_ENABLE_IT(g_huart, UART_IT_RXNE);
    HAL_UART_Receive_IT(g_huart, g_rx_buffer, 1);
}

/* ===== 打印函数 ===== */
void Debug_Printf(const char *format, ...)
{
    char buffer[256];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    HAL_UART_Transmit(g_huart, (uint8_t*)buffer, strlen(buffer), 100);
}

/* ===== 获取命令 ===== */
uint16_t Debug_GetCommand(uint8_t *buffer, uint16_t max_len)
{
    if (!g_rx_ready || buffer == NULL) return 0;
    uint16_t len = (g_rx_len < max_len) ? g_rx_len : max_len;
    memcpy(buffer, g_rx_buffer, len);
    g_rx_ready = 0;
    g_rx_len = 0;
    return len;
}

/* ===== HAL 接收完成回调 ===== */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        if (g_rx_len < sizeof(g_rx_buffer) - 1) {
            g_rx_buffer[g_rx_len++] = g_rx_buffer[0];
        }
        HAL_UART_Receive_IT(g_huart, g_rx_buffer, 1);
    }
}

/* ===== USART2 空闲中断处理（需在 stm32f4xx_it.c 中调用） ===== */
void USART2_IRQHandler_Callback(void)
{
    if (__HAL_UART_GET_FLAG(g_huart, UART_FLAG_IDLE) != RESET) {
        __HAL_UART_CLEAR_IDLEFLAG(g_huart);
        g_rx_ready = 1;
        /* 重新开始接收 */
        HAL_UART_Receive_IT(g_huart, g_rx_buffer, 1);
    }
}
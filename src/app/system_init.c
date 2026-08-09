/**
 * @file system_init.c
 * @brief 业务层初始化实现
 */

#include "system_init.h"
#include "uart_debug.h"
#include "rs485_driver.h"
#include "data_upload.h"
#include "yz_aim_driver.h"

static void PrintStartupInfo(void)
{
    Debug_Printf("\r\n========================================\r\n");
    Debug_Printf("  下肢康复设备 STM32F407 系统启动\r\n");
    Debug_Printf("  编译时间: %s %s\r\n", __DATE__, __TIME__);
    Debug_Printf("========================================\r\n");
    Debug_Printf("[OK] 调试串口 USART2 @ 115200\r\n");
    Debug_Printf("[OK] RS485 电机通信 USART3 @ 19200\r\n");
}

static void InitAllMotors(void)
{
    Debug_Printf("[OK] 初始化电机...\r\n");
    for (int i = 1; i <= 4; i++) {
        ModbusStatus_t ret = YZ_Motor_Init((uint8_t)i);
        if (ret == MB_OK) {
            Debug_Printf("  Motor %d: 初始化成功\r\n", i);
        } else {
            Debug_Printf("  Motor %d: 初始化失败 (code:%d)\r\n", i, ret);
        }
        /* 默认禁止，由康复任务控制 */
        YZ_Motor_Enable((uint8_t)i, false);
    }
    Debug_Printf("[OK] 所有电机已禁止 (待康复任务启动)\r\n");
}

void System_Business_Init(void)
{
    /* 1. 调试串口 */
    Debug_UART_Init();

    /* 2. RS485 驱动 */
    RS485_Init();

    /* 3. 打印启动信息 */
    PrintStartupInfo();

    /* 4. 初始化所有电机 */
    InitAllMotors();

    /* 5. 系统数据初始化 */
    DataUpload_UpdateData();
    Debug_Printf("[OK] 系统数据初始化完成\r\n");
    Debug_Printf("========================================\r\n\n");
}
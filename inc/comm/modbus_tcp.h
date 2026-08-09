/**
 * @file modbus_tcp.h
 * @brief Modbus TCP服务器头文件
 */

#ifndef __MODBUS_TCP_H
#define __MODBUS_TCP_H

#include "lwip/sockets.h"
#include "lwip/netdb.h"
#include "lwip/sys.h"

/*--------------------------- 配置 ---------------------------*/

#define MODBUS_TCP_PORT         502         /* Modbus标准端口 */
#define MODBUS_TCP_MAX_CLIENTS  5           /* 最大并发客户端 */
#define MODBUS_TCP_RX_BUF_SIZE  256         /* 接收缓冲区 */

/*--------------------------- 函数声明 ---------------------------*/

/**
 * @brief Modbus TCP服务器任务入口
 * @param pvParameters 任务参数
 */
void ModbusTCP_ServerTask(void *pvParameters);

/**
 * @brief 初始化Modbus TCP服务器 (在任务启动前调用)
 */
void ModbusTCP_Init(void);

/**
 * @brief 向所有连接的客户端广播数据
 * @param data 数据指针
 * @param len 数据长度
 */
void ModbusTCP_Broadcast(uint8_t *data, uint16_t len);

#endif /* __MODBUS_TCP_H */
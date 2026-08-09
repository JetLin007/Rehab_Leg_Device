/**
 * @file modbus_tcp.c
 * @brief Modbus TCP服务器实现
 */

#include "modbus_tcp.h"
#include "data_upload.h"
#include "rehab_mode.h"
#include "safety_task.h"
#include <string.h>

/* 客户端列表 */
static int g_client_fds[MODBUS_TCP_MAX_CLIENTS] = {0};
static uint8_t g_rx_buffer[MODBUS_TCP_RX_BUF_SIZE];

/*--------------------------- Modbus TCP协议处理 ---------------------------*/

/**
 * @brief 处理Modbus TCP请求
 * @param client_fd 客户端socket
 * @param request 请求数据
 * @param len 请求长度
 */
static void ProcessModbusRequest(int client_fd, uint8_t *request, uint16_t len)
{
    if (len < 7) return;  /* MBAP (7字节) + 数据 */

    uint16_t transaction_id = (request[0] << 8) | request[1];
    uint16_t protocol_id = (request[2] << 8) | request[3];
    uint16_t data_len = (request[4] << 8) | request[5];
    uint8_t unit_id = request[6];

    (void)protocol_id;   /* 未使用 */
    (void)data_len;      /* 未使用 */

    uint8_t function_code = request[7];

    /* 响应数据缓冲区 */
    uint8_t response[256];
    uint16_t resp_len = 0;

    /* 构建响应头 (MBAP) */
    response[0] = (transaction_id >> 8) & 0xFF;
    response[1] = transaction_id & 0xFF;
    response[2] = 0x00;  /* 协议标识 */
    response[3] = 0x00;
    response[4] = 0x00;  /* 长度: 待填充 */
    response[5] = 0x00;
    response[6] = unit_id;

    /* 处理功能码 */
    switch (function_code) {
        case 0x03:  /* 读保持寄存器 */
        {
            uint16_t start_addr = (request[8] << 8) | request[9];
            uint16_t reg_count = (request[10] << 8) | request[11];

            if (reg_count > 125) {
                /* 异常响应: 非法数据值 */
                response[7] = function_code | 0x80;
                response[8] = 0x03;  /* 非法数据值 */
                resp_len = 9;
                break;
            }

            SystemData_t *sys_data = DataUpload_GetSystemData();

            response[7] = function_code;
            response[8] = reg_count * 2;  /* 数据字节数 */
            uint8_t *data_ptr = &response[9];

            /* 映射寄存器地址到系统数据 */
            for (uint16_t i = 0; i < reg_count; i++) {
                uint16_t reg_addr = start_addr + i;
                uint16_t value = 0;

                switch (reg_addr) {
                    case 0x0000: /* 系统状态 */
                        value = sys_data->sys_state;
                        break;
                    case 0x0001: /* 康复模式 */
                        value = sys_data->rehab_mode;
                        break;
                    case 0x0010: /* 电机1位置 (高16位) */
                        value = (sys_data->motors[0].position >> 16) & 0xFFFF;
                        break;
                    case 0x0011: /* 电机1位置 (低16位) */
                        value = sys_data->motors[0].position & 0xFFFF;
                        break;
                    case 0x0012: /* 电机1速度 */
                        value = sys_data->motors[0].speed;
                        break;
                    case 0x0013: /* 电机1电流 */
                        value = sys_data->motors[0].current;
                        break;
                    case 0x0014: /* 电机1温度 */
                        value = sys_data->motors[0].temperature;
                        break;
                    case 0x0015: /* 电机1报警 */
                        value = sys_data->motors[0].alarm_code & 0xFFFF;
                        break;
                    /* 电机2-4类似, 偏移0x10 */
                    case 0x0020 ... 0x002F:
                    {
                        int idx = (reg_addr - 0x0020) / 0x10;
                        int offset = (reg_addr - 0x0020) % 0x10;
                        if (idx < MOTOR_COUNT) {
                            switch (offset) {
                                case 0x00: value = (sys_data->motors[idx].position >> 16) & 0xFFFF; break;
                                case 0x01: value = sys_data->motors[idx].position & 0xFFFF; break;
                                case 0x02: value = sys_data->motors[idx].speed; break;
                                case 0x03: value = sys_data->motors[idx].current; break;
                                case 0x04: value = sys_data->motors[idx].temperature; break;
                                case 0x05: value = sys_data->motors[idx].alarm_code & 0xFFFF; break;
                                default: value = 0; break;
                            }
                        }
                        break;
                    }
                    case 0x0030: /* 急停状态 */
                        value = sys_data->emergency_active;
                        break;
                    case 0x0031: /* 限位状态 */
                        value = sys_data->limit_triggered;
                        break;
                    default:
                        value = 0;
                        break;
                }

                *data_ptr++ = (value >> 8) & 0xFF;
                *data_ptr++ = value & 0xFF;
            }

            resp_len = 9 + reg_count * 2;
            break;
        }

        case 0x06:  /* 写单个寄存器 */
        {
            uint16_t reg_addr = (request[8] << 8) | request[9];
            uint16_t value = (request[10] << 8) | request[11];

            /* 处理写操作 */
            switch (reg_addr) {
                case 0x0000: /* 系统状态 (写0x01启动, 0x00停止) */
                    Rehab_StartStop(value == 1);
                    break;
                case 0x0001: /* 康复模式 */
                    if (value <= REHAB_MODE_FREE) {
                        Rehab_SetMode((RehabMode_t)value);
                    }
                    break;
                case 0x0002: /* 摆动幅度 (脉冲数) */
                    Rehab_SetSwingParams(value, Rehab_GetContext()->swing_period_ms);
                    break;
                case 0x0003: /* 摆动周期 (ms) */
                    Rehab_SetSwingParams(Rehab_GetContext()->swing_amplitude, value);
                    break;
                case 0x0004: /* 急停复位 (写1清除) */
                    if (value == 1) {
                        Safety_ClearAlarm();
                    }
                    break;
                default:
                    /* 不支持写入的寄存器 */
                    response[7] = function_code | 0x80;
                    response[8] = 0x02;  /* 非法数据地址 */
                    resp_len = 9;
                    break;
            }

            if (resp_len == 0) {
                /* 写成功: 回显请求 */
                memcpy(response, request, 12);
                resp_len = 12;
            }
            break;
        }

        default:
            /* 不支持的功能码 */
            response[7] = function_code | 0x80;
            response[8] = 0x01;  /* 非法功能 */
            resp_len = 9;
            break;
    }

    /* 更新响应长度 (MBAP) */
    response[4] = ((resp_len - 6) >> 8) & 0xFF;
    response[5] = (resp_len - 6) & 0xFF;

    /* 发送响应 */
    send(client_fd, response, resp_len, 0);
}

/*--------------------------- 服务器实现 ---------------------------*/

void ModbusTCP_Init(void)
{
    for (int i = 0; i < MODBUS_TCP_MAX_CLIENTS; i++) {
        g_client_fds[i] = -1;
    }
}

void ModbusTCP_ServerTask(void *pvParameters)
{
    int server_fd;
    struct sockaddr_in server_addr;

    ModbusTCP_Init();

    /* 创建socket */
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        return;
    }

    /* 绑定地址 */
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(MODBUS_TCP_PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        close(server_fd);
        return;
    }

    /* 监听 */
    if (listen(server_fd, MODBUS_TCP_MAX_CLIENTS) < 0) {
        close(server_fd);
        return;
    }

    for (;;) {
        int client_fd = accept(server_fd, NULL, NULL);

        if (client_fd >= 0) {
            /* 处理客户端请求 (非阻塞) */
            for (;;) {
                int len = recv(client_fd, g_rx_buffer, MODBUS_TCP_RX_BUF_SIZE, 0);

                if (len <= 0) {
                    break;  /* 客户端断开或错误 */
                }

                ProcessModbusRequest(client_fd, g_rx_buffer, len);
            }

            close(client_fd);
        }

        /* 任务延时, 释放CPU */
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void ModbusTCP_Broadcast(uint8_t *data, uint16_t len)
{
    for (int i = 0; i < MODBUS_TCP_MAX_CLIENTS; i++) {
        if (g_client_fds[i] > 0) {
            send(g_client_fds[i], data, len, 0);
        }
    }
}
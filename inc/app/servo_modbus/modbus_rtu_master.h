/**
 * @file modbus_rtu_master.h
 * @brief Modbus RTU 主站协议头文件
 */

#ifndef __MODBUS_RTU_MASTER_H
#define __MODBUS_RTU_MASTER_H

#include "common.h"

/*--------------------------- 返回状态 ---------------------------*/

typedef enum {
    MB_OK = 0,                  /* 操作成功 */
    MB_ERR_TIMEOUT,             /* 超时 */
    MB_ERR_CRC,                 /* CRC校验错误 */
    MB_ERR_SLAVE,               /* 从站响应异常 */
    MB_ERR_INVALID_PARAM,       /* 无效参数 */
    MB_ERR_BUSY,                /* 总线繁忙 */
    MB_ERR_TX_FAULT             /* 发送失败 */
} ModbusStatus_t;

/*--------------------------- 功能码 ---------------------------*/

#define MB_FUNC_READ_HOLDING     0x03
#define MB_FUNC_READ_INPUT       0x04
#define MB_FUNC_WRITE_SINGLE     0x06
#define MB_FUNC_WRITE_MULTIPLE   0x10

/*--------------------------- 函数声明 ---------------------------*/

/**
 * @brief 计算Modbus CRC16
 * @param data 数据指针
 * @param len 数据长度
 * @return 16位CRC值
 */
uint16_t Modbus_CRC16(uint8_t *data, uint16_t len);

/**
 * @brief 读取保持寄存器 (功能码03)
 * @param slave_addr 从站地址 (1-247)
 * @param reg_addr 寄存器起始地址
 * @param count 寄存器数量 (最大125)
 * @param out_data 输出数据缓冲区 (至少count*2字节)
 * @return ModbusStatus_t
 */
ModbusStatus_t Modbus_ReadHoldingRegs(uint8_t slave_addr,
                                      uint16_t reg_addr,
                                      uint16_t count,
                                      uint16_t *out_data);

/**
 * @brief 写单个寄存器 (功能码06)
 * @param slave_addr 从站地址
 * @param reg_addr 寄存器地址
 * @param value 写入值
 * @return ModbusStatus_t
 */
ModbusStatus_t Modbus_WriteSingleReg(uint8_t slave_addr,
                                     uint16_t reg_addr,
                                     uint16_t value);

/**
 * @brief 写多个寄存器 (功能码10)
 * @param slave_addr 从站地址
 * @param reg_addr 起始寄存器地址
 * @param count 寄存器数量
 * @param data 数据指针 (每个寄存器2字节, 大端)
 * @return ModbusStatus_t
 */
ModbusStatus_t Modbus_WriteMultipleRegs(uint8_t slave_addr,
                                        uint16_t reg_addr,
                                        uint16_t count,
                                        uint8_t *data);

/**
 * @brief 发送32位绝对位置指令 (专用功能码10)
 * @param slave_addr 从站地址
 * @param position 32位位置值 (有符号)
 * @return ModbusStatus_t
 */
ModbusStatus_t Modbus_WriteAbsolutePos(uint8_t slave_addr,
                                       int32_t position);

#endif /* __MODBUS_RTU_MASTER_H */
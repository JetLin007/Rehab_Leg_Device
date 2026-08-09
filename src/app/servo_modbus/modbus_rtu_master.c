/**
 * @file modbus_rtu_master.c
 * @brief Modbus RTU 主站协议实现
 */

#include "modbus_rtu_master.h"
#include "rs485_driver.h"
#include <string.h>

/* 接收超时时间 (ms) */
#define MB_RX_TIMEOUT_MS        200

/* 最大帧长度 */
#define MB_FRAME_MAX_LEN        256

/*--------------------------- CRC16计算 ---------------------------*/

uint16_t Modbus_CRC16(uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;

    for (uint16_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ 0xA001;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

/*--------------------------- 辅助函数 ---------------------------*/

/**
 * @brief 发送请求并等待响应
 * @param tx_data 发送帧
 * @param tx_len 发送长度
 * @param rx_data 接收缓冲区
 * @param rx_max_len 最大接收长度
 * @param out_len 实际接收长度
 * @return ModbusStatus_t
 */
static ModbusStatus_t Modbus_Transceive(uint8_t *tx_data, uint16_t tx_len,
                                        uint8_t *rx_data, uint16_t rx_max_len,
                                        uint16_t *out_len)
{
    uint8_t retry = RS485_RETRY_COUNT;

    while (retry--) {
        /* 发送并接收 */
        uint16_t rx_len = RS485_Transceive(tx_data, tx_len,
                                           rx_data, rx_max_len,
                                           MB_RX_TIMEOUT_MS);

        if (rx_len == 0) {
            continue;  /* 超时，重试 */
        }

        /* 检查最小帧长度 */
        if (rx_len < 5) {
            continue;
        }

        /* 检查从站地址是否匹配 */
        if (rx_data[0] != tx_data[0]) {
            continue;
        }

        /* 检查CRC (包含两个CRC字节) */
        uint16_t crc_calc = Modbus_CRC16(rx_data, rx_len - 2);
        uint16_t crc_recv = (rx_data[rx_len - 1] << 8) | rx_data[rx_len - 2];
        if (crc_calc != crc_recv) {
            return MB_ERR_CRC;
        }

        *out_len = rx_len;
        return MB_OK;
    }

    return MB_ERR_TIMEOUT;
}

/**
 * @brief 检查异常响应
 */
static bool Modbus_IsException(uint8_t *frame, uint16_t len)
{
    if (len < 5) return false;
    if ((frame[1] & 0x80) != 0) {
        return true;  /* 功能码最高位为1表示异常 */
    }
    return false;
}

/*--------------------------- 公开API ---------------------------*/

ModbusStatus_t Modbus_ReadHoldingRegs(uint8_t slave_addr,
                                      uint16_t reg_addr,
                                      uint16_t count,
                                      uint16_t *out_data)
{
    if (slave_addr == 0 || slave_addr > 247) return MB_ERR_INVALID_PARAM;
    if (count == 0 || count > 125) return MB_ERR_INVALID_PARAM;
    if (out_data == NULL) return MB_ERR_INVALID_PARAM;

    uint8_t tx[8];
    uint8_t rx[MB_FRAME_MAX_LEN];
    uint16_t rx_len = 0;

    /* 构建请求帧 */
    tx[0] = slave_addr;
    tx[1] = MB_FUNC_READ_HOLDING;
    tx[2] = (reg_addr >> 8) & 0xFF;
    tx[3] = reg_addr & 0xFF;
    tx[4] = (count >> 8) & 0xFF;
    tx[5] = count & 0xFF;

    uint16_t crc = Modbus_CRC16(tx, 6);
    tx[6] = crc & 0xFF;
    tx[7] = (crc >> 8) & 0xFF;

    /* 发送并接收 */
    ModbusStatus_t status = Modbus_Transceive(tx, 8, rx, MB_FRAME_MAX_LEN, &rx_len);
    if (status != MB_OK) {
        return status;
    }

    /* 检查异常响应 */
    if (Modbus_IsException(rx, rx_len)) {
        return MB_ERR_SLAVE;
    }

    /* 解析数据 */
    uint16_t data_len = rx[2];  /* 数据字节数 */
    if (data_len != count * 2) {
        return MB_ERR_SLAVE;
    }

    for (uint16_t i = 0; i < count; i++) {
        out_data[i] = (rx[3 + i * 2] << 8) | rx[4 + i * 2];
    }

    return MB_OK;
}

ModbusStatus_t Modbus_WriteSingleReg(uint8_t slave_addr,
                                     uint16_t reg_addr,
                                     uint16_t value)
{
    if (slave_addr == 0 || slave_addr > 247) return MB_ERR_INVALID_PARAM;

    uint8_t tx[8];
    uint8_t rx[MB_FRAME_MAX_LEN];
    uint16_t rx_len = 0;

    /* 构建请求帧 */
    tx[0] = slave_addr;
    tx[1] = MB_FUNC_WRITE_SINGLE;
    tx[2] = (reg_addr >> 8) & 0xFF;
    tx[3] = reg_addr & 0xFF;
    tx[4] = (value >> 8) & 0xFF;
    tx[5] = value & 0xFF;

    uint16_t crc = Modbus_CRC16(tx, 6);
    tx[6] = crc & 0xFF;
    tx[7] = (crc >> 8) & 0xFF;

    /* 发送并接收 */
    ModbusStatus_t status = Modbus_Transceive(tx, 8, rx, MB_FRAME_MAX_LEN, &rx_len);
    if (status != MB_OK) {
        return status;
    }

    /* 检查异常响应 */
    if (Modbus_IsException(rx, rx_len)) {
        return MB_ERR_SLAVE;
    }

    /* 验证响应数据是否与请求匹配 */
    if (rx[2] != tx[2] || rx[3] != tx[3] ||
        rx[4] != tx[4] || rx[5] != tx[5]) {
        return MB_ERR_SLAVE;
    }

    return MB_OK;
}

ModbusStatus_t Modbus_WriteMultipleRegs(uint8_t slave_addr,
                                        uint16_t reg_addr,
                                        uint16_t count,
                                        uint8_t *data)
{
    if (slave_addr == 0 || slave_addr > 247) return MB_ERR_INVALID_PARAM;
    if (count == 0 || count > 123) return MB_ERR_INVALID_PARAM;
    if (data == NULL) return MB_ERR_INVALID_PARAM;

    uint8_t tx[MB_FRAME_MAX_LEN];
    uint8_t rx[MB_FRAME_MAX_LEN];
    uint16_t rx_len = 0;

    uint16_t byte_count = count * 2;
    uint16_t idx = 0;

    /* 构建请求帧 */
    tx[idx++] = slave_addr;
    tx[idx++] = MB_FUNC_WRITE_MULTIPLE;
    tx[idx++] = (reg_addr >> 8) & 0xFF;
    tx[idx++] = reg_addr & 0xFF;
    tx[idx++] = (count >> 8) & 0xFF;
    tx[idx++] = count & 0xFF;
    tx[idx++] = byte_count;

    /* 复制数据 (大端: 高字节在前) */
    memcpy(&tx[idx], data, byte_count);
    idx += byte_count;

    uint16_t crc = Modbus_CRC16(tx, idx);
    tx[idx++] = crc & 0xFF;
    tx[idx++] = (crc >> 8) & 0xFF;

    /* 发送并接收 */
    ModbusStatus_t status = Modbus_Transceive(tx, idx, rx, MB_FRAME_MAX_LEN, &rx_len);
    if (status != MB_OK) {
        return status;
    }

    /* 检查异常响应 */
    if (Modbus_IsException(rx, rx_len)) {
        return MB_ERR_SLAVE;
    }

    return MB_OK;
}

ModbusStatus_t Modbus_WriteAbsolutePos(uint8_t slave_addr,
                                       int32_t position)
{
    if (slave_addr == 0 || slave_addr > 247) return MB_ERR_INVALID_PARAM;

    /* 构建数据: 寄存器地址0x0C, 2个寄存器, 32位有符号数 */
    uint8_t data[4];
    data[0] = (position >> 24) & 0xFF;
    data[1] = (position >> 16) & 0xFF;
    data[2] = (position >> 8) & 0xFF;
    data[3] = position & 0xFF;

    return Modbus_WriteMultipleRegs(slave_addr, 0x0C, 2, data);
}
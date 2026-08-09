/**
 * @file yz_aim_driver.c
 * @brief YZ-AIM系列力矩伺服电机驱动实现
 */
#include "stm32f4xx_hal.h"
#include "yz_aim_driver.h"

/*--------------------------- 默认参数 ---------------------------*/

#define YZ_DEFAULT_ACCEL         20000   /* 默认加速度 20000 RPM/s */
#define YZ_DEFAULT_SPEED         1000    /* 默认转速 1000 RPM */
#define YZ_DEFAULT_POS_KP        2000    /* 默认位置KP */

/*--------------------------- 内部辅助函数 ---------------------------*/

/**
 * @brief 将32位有符号数转换为Modbus数据数组 (大端)
 */
static void Int32ToModbusData(int32_t value, uint8_t *data)
{
    data[0] = (value >> 24) & 0xFF;
    data[1] = (value >> 16) & 0xFF;
    data[2] = (value >> 8) & 0xFF;
    data[3] = value & 0xFF;
}

/**
 * @brief 从Modbus数据数组解析32位有符号数
 */
static int32_t ModbusDataToInt32(uint8_t *data)
{
    return (int32_t)((data[0] << 24) | (data[1] << 16) |
                     (data[2] << 8) | data[3]);
}

/*--------------------------- 公开API实现 ---------------------------*/

ModbusStatus_t YZ_Motor_Init(uint8_t slave_addr)
{
    ModbusStatus_t ret;

    /* 1. Modbus使能 */
    ret = Modbus_WriteSingleReg(slave_addr, YZ_REG_MODBUS_ENABLE, 1);
    if (ret != MB_OK) return ret;

    /* 2. 设置默认加速度 */
    ret = Modbus_WriteSingleReg(slave_addr, YZ_REG_ACCELERATION, YZ_DEFAULT_ACCEL);
    if (ret != MB_OK) return ret;

    /* 3. 设置默认速度 */
    ret = Modbus_WriteSingleReg(slave_addr, YZ_REG_TARGET_SPEED, YZ_DEFAULT_SPEED);
    if (ret != MB_OK) return ret;

    /* 4. 设置位置环KP */
    ret = Modbus_WriteSingleReg(slave_addr, YZ_REG_POSITION_KP, YZ_DEFAULT_POS_KP);
    if (ret != MB_OK) return ret;

    /* 5. 保存参数 */
    ret = YZ_Motor_SaveParams(slave_addr);
    if (ret != MB_OK) return ret;

    return MB_OK;
}

ModbusStatus_t YZ_Motor_Enable(uint8_t slave_addr, bool enable)
{
    return Modbus_WriteSingleReg(slave_addr, YZ_REG_OUTPUT_ENABLE, enable ? 1 : 0);
}

ModbusStatus_t YZ_Motor_SetSpeed(uint8_t slave_addr, uint16_t rpm)
{
    if (rpm > MOTOR_MAX_RPM) rpm = MOTOR_MAX_RPM;
    return Modbus_WriteSingleReg(slave_addr, YZ_REG_TARGET_SPEED, rpm);
}

ModbusStatus_t YZ_Motor_SetAccel(uint8_t slave_addr, uint16_t accel)
{
    if (accel > 60098) accel = 60098;
    return Modbus_WriteSingleReg(slave_addr, YZ_REG_ACCELERATION, accel);
}

ModbusStatus_t YZ_Motor_SetGear(uint8_t slave_addr,
                                uint16_t numerator,
                                uint16_t denominator)
{
    if (numerator == 0 || denominator == 0) return MB_ERR_INVALID_PARAM;

    ModbusStatus_t ret;
    ret = Modbus_WriteSingleReg(slave_addr, YZ_REG_GEAR_NUMERATOR, numerator);
    if (ret != MB_OK) return ret;

    ret = Modbus_WriteSingleReg(slave_addr, YZ_REG_GEAR_DENOMINATOR, denominator);
    if (ret != MB_OK) return ret;

    return MB_OK;
}

ModbusStatus_t YZ_Motor_SetPosKp(uint8_t slave_addr, uint16_t kp)
{
    if (kp < 60) kp = 60;
    if (kp > 30000) kp = 30000;
    return Modbus_WriteSingleReg(slave_addr, YZ_REG_POSITION_KP, kp);
}

ModbusStatus_t YZ_Motor_MoveAbsolute(uint8_t slave_addr, int32_t position)
{
    /* 使用功能码0x10写入地址0x0C (2个寄存器) */
    uint8_t data[4];
    Int32ToModbusData(position, data);
    return Modbus_WriteMultipleRegs(slave_addr, YZ_REG_TARGET_POS_LOW, 2, data);
}

ModbusStatus_t YZ_Motor_MoveRelative(uint8_t slave_addr, int32_t delta)
{
    /* 首先读取当前位置 */
    int32_t current_pos;
    ModbusStatus_t ret = YZ_Motor_ReadPosition(slave_addr, &current_pos);
    if (ret != MB_OK) return ret;

    /* 计算目标位置 */
    int32_t target_pos = current_pos + delta;

    /* 发送绝对位置指令 */
    return YZ_Motor_MoveAbsolute(slave_addr, target_pos);
}

ModbusStatus_t YZ_Motor_ReadPosition(uint8_t slave_addr, int32_t *out_position)
{
    uint16_t data[2];
    ModbusStatus_t ret = Modbus_ReadHoldingRegs(slave_addr, YZ_REG_ABS_POS_LOW, 2, data);
    if (ret != MB_OK) return ret;

    *out_position = (int32_t)((data[1] << 16) | data[0]);
    return MB_OK;
}

ModbusStatus_t YZ_Motor_ReadAllData(uint8_t slave_addr, MotorData_t *data)
{
    if (data == NULL) return MB_ERR_INVALID_PARAM;

    uint16_t regs[8];
    ModbusStatus_t ret;

    /* 批量读取寄存器 0x0E ~ 0x13 (8个寄存器) */
    ret = Modbus_ReadHoldingRegs(slave_addr, 0x0E, 8, regs);
    if (ret != MB_OK) return ret;

    data->id = slave_addr;
    data->alarm_code = regs[0];
    data->current = regs[1];
    data->speed = (int16_t)(regs[2] / 100);  /* 实际转速 = 值/100 */
    data->voltage = regs[3];
    data->temperature = regs[4];
    data->pwm_output = (int16_t)regs[5];

    /* 判断状态 */
    if (data->alarm_code != 0) {
        data->state = MOTOR_STATE_ALARM;
    } else {
        data->state = MOTOR_STATE_OK;
    }

    /* 读取位置 */
    ret = YZ_Motor_ReadPosition(slave_addr, &data->position);
    if (ret != MB_OK) return ret;

    return MB_OK;
}

ModbusStatus_t YZ_Motor_ReadAlarm(uint8_t slave_addr, uint32_t *out_alarm)
{
    uint16_t alarm;
    ModbusStatus_t ret = Modbus_ReadHoldingRegs(slave_addr, YZ_REG_ALARM_CODE, 1, &alarm);
    if (ret != MB_OK) return ret;

    *out_alarm = alarm;
    return MB_OK;
}

ModbusStatus_t YZ_Motor_ClearAlarm(uint8_t slave_addr)
{
    /* 通过写0到报警寄存器清除报警 (部分型号支持) */
    /* 或者通过重新上电使能清除 */
    return Modbus_WriteSingleReg(slave_addr, YZ_REG_OUTPUT_ENABLE, 0);
}

ModbusStatus_t YZ_Motor_SaveParams(uint8_t slave_addr)
{
    return Modbus_WriteSingleReg(slave_addr, YZ_REG_SAVE_FLAG, 1);
}

ModbusStatus_t YZ_Motor_Reset(uint8_t slave_addr)
{
    /* 软件复位: 写0x80到Modbus使能寄存器 (部分型号支持) */
    /* 此处通过禁用再使能来实现软复位 */
    ModbusStatus_t ret;

    ret = Modbus_WriteSingleReg(slave_addr, YZ_REG_OUTPUT_ENABLE, 0);
    if (ret != MB_OK) return ret;

    HAL_Delay(100);

    ret = Modbus_WriteSingleReg(slave_addr, YZ_REG_OUTPUT_ENABLE, 1);
    if (ret != MB_OK) return ret;

    return MB_OK;
}
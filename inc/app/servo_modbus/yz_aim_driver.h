/**
 * @file yz_aim_driver.h
 * @brief YZ-AIM系列力矩伺服电机驱动头文件
 * @note 基于YZ-AIM用户手册v2.56
 */

#ifndef __YZ_AIM_DRIVER_H
#define __YZ_AIM_DRIVER_H

#include "common.h"
#include "modbus_rtu_master.h"

/*--------------------------- 电机寄存器地址 (Modbus) ---------------------------*/

#define YZ_REG_MODBUS_ENABLE       0x0000  /* Modbus使能 (0/1) */
#define YZ_REG_OUTPUT_ENABLE       0x0001  /* 驱动器输出使能 (0/1) */
#define YZ_REG_TARGET_SPEED        0x0002  /* 目标速度 (0-3000 RPM) */
#define YZ_REG_ACCELERATION        0x0003  /* 加速度 (0-60098) */
#define YZ_REG_WEAK_ANGLE          0x0004  /* 弱磁角度 */
#define YZ_REG_SPEED_KP            0x0005  /* 速度环KP */
#define YZ_REG_SPEED_KI            0x0006  /* 速度环积分时间 */
#define YZ_REG_POSITION_KP         0x0007  /* 位置环KP */
#define YZ_REG_SPEED_FEEDFORWARD   0x0008  /* 速度前馈 */
#define YZ_REG_DIR_POLARITY        0x0009  /* DIR极性 */
#define YZ_REG_GEAR_NUMERATOR      0x000A  /* 电子齿轮分子 */
#define YZ_REG_GEAR_DENOMINATOR    0x000B  /* 电子齿轮分母 */
#define YZ_REG_TARGET_POS_LOW      0x000C  /* 目标位置低16位 */
#define YZ_REG_TARGET_POS_HIGH     0x000D  /* 目标位置高16位 */
#define YZ_REG_ALARM_CODE          0x000E  /* 报警代码 (只读) */
#define YZ_REG_CURRENT             0x000F  /* 电流 (只读) x/2000 A */
#define YZ_REG_SPEED_CURRENT       0x0010  /* 当前转速 (只读) RPM*100 */
#define YZ_REG_VOLTAGE             0x0011  /* 电压 (只读) x/327 V */
#define YZ_REG_TEMPERATURE         0x0012  /* 温度 (只读) °C */
#define YZ_REG_PWM_OUTPUT          0x0013  /* PWM输出 (只读) */
#define YZ_REG_SAVE_FLAG           0x0014  /* 参数保存标志 */
#define YZ_REG_DEVICE_ADDR         0x0015  /* 设备地址 (只读) */
#define YZ_REG_ABS_POS_LOW         0x0016  /* 绝对位置低16位 */
#define YZ_REG_ABS_POS_HIGH        0x0017  /* 绝对位置高16位 */
#define YZ_REG_STALL_LIMIT         0x0018  /* 堵转限制 */
#define YZ_REG_SPECIAL_FUNC        0x0019  /* 特殊功能 */

/*--------------------------- 报警代码 ---------------------------*/

#define YZ_ALARM_OVER_CURRENT      0x0001
#define YZ_ALARM_OVER_VOLTAGE      0x0002
#define YZ_ALARM_STALL             0x0004
#define YZ_ALARM_OVER_TEMP         0x0008
#define YZ_ALARM_COMM_ERR          0x0010

/*--------------------------- 函数声明 ---------------------------*/

/**
 * @brief 初始化YZ-AIM电机驱动 (配置默认参数)
 * @param slave_addr 电机Modbus地址
 * @return ModbusStatus_t
 */
ModbusStatus_t YZ_Motor_Init(uint8_t slave_addr);

/**
 * @brief 电机使能
 * @param slave_addr Modbus地址
 * @param enable true:使能, false:禁止
 * @return ModbusStatus_t
 */
ModbusStatus_t YZ_Motor_Enable(uint8_t slave_addr, bool enable);

/**
 * @brief 设置目标速度 (位置模式下限制最大速度)
 * @param slave_addr Modbus地址
 * @param rpm 转速 (0-3000)
 * @return ModbusStatus_t
 */
ModbusStatus_t YZ_Motor_SetSpeed(uint8_t slave_addr, uint16_t rpm);

/**
 * @brief 设置加速度
 * @param slave_addr Modbus地址
 * @param accel 加速度 (RPM/s), 0-60098
 * @return ModbusStatus_t
 */
ModbusStatus_t YZ_Motor_SetAccel(uint8_t slave_addr, uint16_t accel);

/**
 * @brief 设置电子齿轮
 * @param slave_addr Modbus地址
 * @param numerator 分子 (1-65535)
 * @param denominator 分母 (1-65535)
 * @return ModbusStatus_t
 */
ModbusStatus_t YZ_Motor_SetGear(uint8_t slave_addr,
                                uint16_t numerator,
                                uint16_t denominator);

/**
 * @brief 设置位置环比例系数 (刚性)
 * @param slave_addr Modbus地址
 * @param kp 60-30000, 越大刚性越强
 * @return ModbusStatus_t
 */
ModbusStatus_t YZ_Motor_SetPosKp(uint8_t slave_addr, uint16_t kp);

/**
 * @brief 发送绝对位置指令 (电机转到指定位置)
 * @param slave_addr Modbus地址
 * @param position 目标位置 (脉冲数, 有符号32位)
 * @return ModbusStatus_t
 */
ModbusStatus_t YZ_Motor_MoveAbsolute(uint8_t slave_addr, int32_t position);

/**
 * @brief 发送增量位置指令 (相对当前位置移动)
 * @param slave_addr Modbus地址
 * @param delta 位置增量 (有符号32位)
 * @return ModbusStatus_t
 */
ModbusStatus_t YZ_Motor_MoveRelative(uint8_t slave_addr, int32_t delta);

/**
 * @brief 读取电机绝对位置
 * @param slave_addr Modbus地址
 * @param out_position 输出位置指针
 * @return ModbusStatus_t
 */
ModbusStatus_t YZ_Motor_ReadPosition(uint8_t slave_addr, int32_t *out_position);

/**
 * @brief 读取电机完整运行数据
 * @param slave_addr Modbus地址
 * @param data 电机数据输出指针
 * @return ModbusStatus_t
 */
ModbusStatus_t YZ_Motor_ReadAllData(uint8_t slave_addr, MotorData_t *data);

/**
 * @brief 读取报警代码
 * @param slave_addr Modbus地址
 * @param out_alarm 报警代码输出指针
 * @return ModbusStatus_t
 */
ModbusStatus_t YZ_Motor_ReadAlarm(uint8_t slave_addr, uint32_t *out_alarm);

/**
 * @brief 清除报警
 * @param slave_addr Modbus地址
 * @return ModbusStatus_t
 */
ModbusStatus_t YZ_Motor_ClearAlarm(uint8_t slave_addr);

/**
 * @brief 保存参数到EEPROM
 * @param slave_addr Modbus地址
 * @return ModbusStatus_t
 */
ModbusStatus_t YZ_Motor_SaveParams(uint8_t slave_addr);

/**
 * @brief 软复位电机
 * @param slave_addr Modbus地址
 * @return ModbusStatus_t
 */
ModbusStatus_t YZ_Motor_Reset(uint8_t slave_addr);

#endif /* __YZ_AIM_DRIVER_H */
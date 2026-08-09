/**
 * @file common.h
 * @brief 项目全局通用定义
 * @author Rehabilitation Leg Device Team
 * @version 1.0
 */

#ifndef __COMMON_H
#define __COMMON_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/*============================ 硬件配置宏 ============================*/

/* 电机参数 */
#define MOTOR_COUNT             4           /* 电机总数: 左右髋膝共4个 */
#define MOTOR_LEFT_HIP          1           /* Modbus地址: 左髋 */
#define MOTOR_LEFT_KNEE         2           /* Modbus地址: 左膝 */
#define MOTOR_RIGHT_HIP         3           /* Modbus地址: 右髋 */
#define MOTOR_RIGHT_KNEE        4           /* Modbus地址: 右膝 */

#define MOTOR_ENCODER_RESOLUTION 32768      /* 编码器单圈脉冲数 (15位) */
#define MOTOR_MAX_RPM           1500        /* 电机最大转速 (RPM) */
#define MOTOR_MAX_TORQUE_PERCENT 90         /* 最大输出百分比 (%) */

/* RS485 通信参数 */
#define RS485_BAUDRATE          19200       /* 与电机通信波特率 */
#define RS485_TIMEOUT_MS        100         /* 等待响应超时 (ms) */
#define RS485_RETRY_COUNT       3           /* 通信重试次数 */

/* 调试串口 */
#define DEBUG_BAUDRATE          115200      /* 调试串口波特率 */

/* 康复模式 */
#define REHAB_PERIOD_MS         50          /* 控制周期 (20Hz) */
#define REHAB_SWING_ANGLE       30          /* 摆动角度 (度) */
#define REHAB_SWING_RPM         500         /* 摆动速度 (RPM) */

/* 安全保护 */
#define SAFETY_CHECK_MS         10          /* 安全检测周期 */
#define SAFETY_MAX_POSITION     30000       /* 最大允许位置 (脉冲) */
#define SAFETY_MIN_POSITION     -30000      /* 最小允许位置 (脉冲) */
#define SAFETY_TEMPERATURE_MAX  85          /* 电机最高温度 (°C) */
#define SAFETY_CURRENT_MAX      5000        /* 最大电流 (mA) */

/* LED 指示 */
#define LED_HEARTBEAT_MS        500         /* 心跳闪烁间隔 (ms) */

/*============================ 状态枚举 ============================*/

/**
 * @brief 系统运行状态
 */
typedef enum {
    SYS_STATE_INIT = 0,         /* 初始化中 */
    SYS_STATE_IDLE,             /* 空闲待机 */
    SYS_STATE_RUNNING,          /* 正常运行 */
    SYS_STATE_PAUSED,           /* 暂停 */
    SYS_STATE_EMERGENCY,        /* 急停 */
    SYS_STATE_ERROR             /* 故障 */
} SystemState_t;

/**
 * @brief 康复模式
 */
typedef enum {
    REHAB_MODE_PASSIVE = 0,     /* 被动康复 (电机驱动) */
    REHAB_MODE_ACTIVE_ASSIST,   /* 主动助力 (检测患者用力) */
    REHAB_MODE_RESISTANCE,      /* 阻力训练 */
    REHAB_MODE_FREE             /* 自由模式 (电机不介入) */
} RehabMode_t;

/**
 * @brief 电机运行状态
 */
typedef enum {
    MOTOR_STATE_OK = 0,         /* 正常 */
    MOTOR_STATE_ALARM,          /* 报警 */
    MOTOR_STATE_OVER_TEMP,      /* 过温 */
    MOTOR_STATE_OVER_CURRENT,   /* 过流 */
    MOTOR_STATE_STALL,          /* 堵转 */
    MOTOR_STATE_COMM_ERROR      /* 通信错误 */
} MotorState_t;

/*============================ 数据结构 ============================*/

/**
 * @brief 单个电机实时数据
 */
typedef struct {
    uint8_t id;                 /* Modbus地址 (1-4) */
    MotorState_t state;         /* 状态 */
    int32_t position;           /* 绝对位置 (脉冲) */
    int16_t speed;              /* 当前转速 (RPM) */
    uint16_t current;           /* 电流 (0.5mA/LSB) */
    uint16_t voltage;           /* 电压 (V/327) */
    uint16_t temperature;       /* 温度 (°C) */
    int16_t pwm_output;         /* PWM输出百分比 */
    uint32_t alarm_code;        /* 报警代码 */
} MotorData_t;

/**
 * @brief 整机数据 (上传给中控机)
 * @note 用于Modbus TCP或UDP上传
 */
typedef struct {
    uint32_t timestamp;         /* 时间戳 (ms) */
    SystemState_t sys_state;    /* 系统状态 */
    RehabMode_t rehab_mode;     /* 康复模式 */
    MotorData_t motors[MOTOR_COUNT]; /* 4个电机数据 */
    float battery_voltage;      /* 电池电压 (V) */
    uint8_t emergency_active;   /* 急停激活标志 */
    uint8_t limit_triggered;    /* 限位触发标志 */
    uint16_t crc;              /* CRC校验 (可选) */
} SystemData_t;

#endif /* __COMMON_H */
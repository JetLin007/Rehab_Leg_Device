/**
 * @file rehab_mode.h
 * @brief 康复运动模式控制头文件
 */

#ifndef __REHAB_MODE_H
#define __REHAB_MODE_H

#include "common.h"
#include "yz_aim_driver.h"

/*--------------------------- 康复参数结构 ---------------------------*/

typedef struct {
    RehabMode_t mode;           /* 当前模式 */
    float target_angle[4];      /* 目标角度 (度) */
    float current_angle[4];     /* 当前角度 (度) */
    float target_speed[4];      /* 目标速度 (RPM) */
    int32_t target_position[4]; /* 目标位置 (脉冲) */
    uint16_t swing_amplitude;   /* 摆动幅度 (脉冲数) */
    uint16_t swing_period_ms;   /* 摆动周期 (ms) */
    uint8_t is_running;         /* 运行标志 */
    uint8_t is_paused;          /* 暂停标志 */
} RehabContext_t;

/*--------------------------- 函数声明 ---------------------------*/

/**
 * @brief 初始化康复控制
 */
void Rehab_Init(void);

/**
 * @brief 康复控制任务入口 (FreeRTOS任务)
 * @param pvParameters 任务参数
 */
void Rehab_Task(void *pvParameters);

/**
 * @brief 设置康复模式
 * @param mode 新模式
 */
void Rehab_SetMode(RehabMode_t mode);

/**
 * @brief 设置摆动参数
 * @param amplitude 摆动幅度 (脉冲数)
 * @param period_ms 摆动周期 (ms)
 */
void Rehab_SetSwingParams(uint16_t amplitude, uint16_t period_ms);

/**
 * @brief 启动/停止康复训练
 * @param start true:启动, false:停止
 */
void Rehab_StartStop(bool start);

/**
 * @brief 暂停/继续
 * @param pause true:暂停, false:继续
 */
void Rehab_PauseResume(bool pause);

/**
 * @brief 获取当前康复上下文
 * @return RehabContext_t* 上下文指针
 */
RehabContext_t* Rehab_GetContext(void);

/**
 * @brief 急停处理
 */
void Rehab_EmergencyStop(void);

#endif /* __REHAB_MODE_H */
/**
 * @file safety_task.h
 * @brief 安全监控任务头文件
 */

#ifndef __SAFETY_TASK_H
#define __SAFETY_TASK_H

#include "common.h"
#include "gpio_safety.h"

/*--------------------------- 函数声明 ---------------------------*/

/**
 * @brief 安全监控任务主循环 (由 CMSIS RTOS V1 包装调用)
 */
void Safety_Task(void const * argument);

/**
 * @brief CMSIS RTOS V1 入口包装 (供 FreeRTOS 调度器调用)
 */
void Safety_Task_Entry(void const * argument);

/**
 * @brief 检查是否处于急停状态
 * @return true: 急停激活, false: 正常
 */
bool Safety_IsEmergency(void);

/**
 * @brief 获取最近一次报警信息
 * @return 报警代码
 */
uint32_t Safety_GetLastAlarm(void);

/**
 * @brief 清除报警状态 (需确认安全后调用)
 */
void Safety_ClearAlarm(void);

/**
 * @brief 急停处理 (可在中断或任务上下文中调用)
 */
void Safety_EmergencyISR(void);

/**
 * @brief 限位触发处理
 * @param motor_id 触发的电机ID (1-4), 0表示通用限位
 */
void Safety_LimitISR(uint8_t motor_id);

#endif /* __SAFETY_TASK_H */
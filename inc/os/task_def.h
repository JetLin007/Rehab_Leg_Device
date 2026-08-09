/**
 * @file task_def.h
 * @brief FreeRTOS 任务定义
 */

#ifndef __TASK_DEF_H
#define __TASK_DEF_H

#include "cmsis_os.h"

/* ===== 任务优先级 ===== */
#define TASK_PRIORITY_SAFETY       osPriorityHigh       /* 安全监控 */
#define TASK_PRIORITY_REHAB        osPriorityAboveNormal/* 康复控制 */
#define TASK_PRIORITY_UPLOAD       osPriorityNormal     /* 数据上传 */
#define TASK_PRIORITY_MODBUS_TCP   osPriorityNormal     /* Modbus TCP */

/* ===== 任务栈大小 (words) ===== */
#define TASK_STACK_SAFETY          512
#define TASK_STACK_REHAB           768
#define TASK_STACK_UPLOAD          512
#define TASK_STACK_MODBUS_TCP      1024

/**
 * @brief 创建所有业务任务
 * @note  在 main.c 中调用
 */
void Tasks_CreateAll(void);

#endif /* __TASK_DEF_H */
/**
 * @file task_def.c
 * @brief FreeRTOS 任务创建实现
 */

#include "task_def.h"

/* 任务句柄 (用于调试) */
osThreadId g_task_safety = NULL;
osThreadId g_task_rehab = NULL;
osThreadId g_task_upload = NULL;
osThreadId g_task_modbus_tcp = NULL;

/* 任务函数声明 (CMSIS RTOS V1 格式) */
void Safety_Task(void const * argument);
void Rehab_Task(void const * argument);
void DataUpload_Task(void const * argument);
void ModbusTCP_ServerTask(void const * argument);

void Tasks_CreateAll(void)
{
    /* 1. 安全监控任务 (最高优先级) */
    osThreadDef(SafetyTask, Safety_Task, TASK_PRIORITY_SAFETY, 0, TASK_STACK_SAFETY);
    g_task_safety = osThreadCreate(osThread(SafetyTask), NULL);

    /* 2. 康复控制任务 */
    osThreadDef(RehabTask, Rehab_Task, TASK_PRIORITY_REHAB, 0, TASK_STACK_REHAB);
    g_task_rehab = osThreadCreate(osThread(RehabTask), NULL);

    /* 3. 数据上传任务 */
    osThreadDef(DataUploadTask, DataUpload_Task, TASK_PRIORITY_UPLOAD, 0, TASK_STACK_UPLOAD);
    g_task_upload = osThreadCreate(osThread(DataUploadTask), NULL);

    /* 4. Modbus TCP 服务器任务 */
    osThreadDef(ModbusTCPTask, ModbusTCP_ServerTask, TASK_PRIORITY_MODBUS_TCP, 0, TASK_STACK_MODBUS_TCP);
    g_task_modbus_tcp = osThreadCreate(osThread(ModbusTCPTask), NULL);
}
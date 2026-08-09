/**
 * @file data_upload.c
 * @brief 数据上传任务实现
 */

#include "data_upload.h"
#include "yz_aim_driver.h"
#include "rehab_mode.h"
#include "safety_task.h"
#include "FreeRTOS.h"
#include "task.h"

/* 系统数据 */
static SystemData_t g_sys_data = {0};

/* 电机地址映射 */
extern const uint8_t g_motor_addr[MOTOR_COUNT];

/*--------------------------- 内部函数 ---------------------------*/

/**
 * @brief 更新所有电机数据
 */
static void UpdateMotorData(void)
{
    for (int i = 0; i < MOTOR_COUNT; i++) {
        YZ_Motor_ReadAllData(g_motor_addr[i], &g_sys_data.motors[i]);
    }
}

/**
 * @brief 更新系统状态
 */
static void UpdateSystemState(void)
{
    /* 检查急停 */
    if (Safety_IsEmergency()) {
        g_sys_data.sys_state = SYS_STATE_EMERGENCY;
        return;
    }

    /* 检查报警 */
    uint32_t alarm = Safety_GetLastAlarm();
    if (alarm != 0) {
        g_sys_data.sys_state = SYS_STATE_ERROR;
        return;
    }

    /* 正常状态 */
    RehabContext_t *ctx = Rehab_GetContext();
    if (ctx->is_running) {
        g_sys_data.sys_state = SYS_STATE_RUNNING;
    } else {
        g_sys_data.sys_state = SYS_STATE_IDLE;
    }
}

/*--------------------------- 公开API实现 ---------------------------*/

void DataUpload_Task(void *pvParameters)
{
    for (;;) {
        /* 更新所有数据 */
        UpdateMotorData();
        UpdateSystemState();

        /* 填充其他信息 */
        g_sys_data.timestamp = HAL_GetTick();
        g_sys_data.rehab_mode = Rehab_GetContext()->mode;
        g_sys_data.emergency_active = Safety_IsEmergency() ? 1 : 0;

        /* 更新限位状态 */
        g_sys_data.limit_triggered = 0;  /* 从安全任务读取 */

        /* 等待下一个周期 (20Hz = 50ms) */
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

SystemData_t* DataUpload_GetSystemData(void)
{
    return &g_sys_data;
}

void DataUpload_UpdateData(void)
{
    UpdateMotorData();
    UpdateSystemState();
}
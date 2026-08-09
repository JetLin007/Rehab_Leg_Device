/**
 * @file safety_task.c
 * @brief 安全监控任务实现
 */

#include "safety_task.h"
#include "yz_aim_driver.h"
#include <string.h>
#include "FreeRTOS.h"      /* ← 添加 */
#include "task.h"          /* ← 添加，提供 vTaskDelay 和 pdMS_TO_TICKS */

/* 安全状态 */
static volatile struct {
    uint8_t emergency_active;   /* 急停激活 */
    uint8_t limit_triggered;    /* 限位触发 (bit0-3对应4个电机) */
    uint32_t last_alarm;        /* 最近报警 */
    uint8_t cleared;            /* 已清除标志 */
} g_safety_state = {0};

/* 电机地址映射 (在 rehab_mode.c 或 data_upload.c 中定义) */
extern const uint8_t g_motor_addr[MOTOR_COUNT];

/*--------------------------- 内部函数 ---------------------------*/

/**
 * @brief 检查所有电机状态
 */
static void Safety_CheckMotors(void)
{
    for (int i = 0; i < MOTOR_COUNT; i++) {
        MotorData_t data;
        ModbusStatus_t ret = YZ_Motor_ReadAllData(g_motor_addr[i], &data);

        if (ret != MB_OK) {
            /* 通信错误 */
            g_safety_state.last_alarm |= (1 << (i + 16));
            continue;
        }

        /* 检查报警 */
        if (data.alarm_code != 0) {
            g_safety_state.last_alarm |= data.alarm_code;

            /* 严重报警立即停机 */
            if (data.alarm_code & (YZ_ALARM_OVER_CURRENT |
                                   YZ_ALARM_STALL |
                                   YZ_ALARM_OVER_TEMP)) {
                Safety_EmergencyISR();
            }
        }

        /* 检查位置限位 */
        if (data.position > SAFETY_MAX_POSITION ||
            data.position < SAFETY_MIN_POSITION) {
            g_safety_state.limit_triggered |= (1 << i);
            Safety_LimitISR(g_motor_addr[i]);
        }

        /* 检查温度 */
        if (data.temperature > SAFETY_TEMPERATURE_MAX) {
            g_safety_state.last_alarm |= YZ_ALARM_OVER_TEMP;
        }

        /* 检查电流 */
        if (data.current > SAFETY_CURRENT_MAX) {
            g_safety_state.last_alarm |= YZ_ALARM_OVER_CURRENT;
        }
    }
}

/*--------------------------- 公开API实现 ---------------------------*/

/**
 * @brief 安全监控任务主循环 (原有实现)
 * @param argument 未使用
 */
void Safety_Task(void const * argument)
{
    (void)argument;  /* 消除未使用参数警告 */

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(SAFETY_CHECK_MS));

        /* 检查急停输入 (硬件) - PF6 */
        if (HAL_GPIO_ReadPin(EMERGENCY_GPIO_PORT, EMERGENCY_GPIO_PIN) == GPIO_PIN_RESET) {
            Safety_EmergencyISR();
        }

        /* 检查限位输入 (硬件) - PF7/PF8 */
        if (HAL_GPIO_ReadPin(LIMIT_LEFT_GPIO_PORT, LIMIT_LEFT_GPIO_PIN) == GPIO_PIN_RESET) {
            Safety_LimitISR(1);  /* 左限位触发 */
        }
        if (HAL_GPIO_ReadPin(LIMIT_RIGHT_GPIO_PORT, LIMIT_RIGHT_GPIO_PIN) == GPIO_PIN_RESET) {
            Safety_LimitISR(2);  /* 右限位触发 */
        }

        /* 检查电机状态 (软件) */
        Safety_CheckMotors();

        /* 如果报警已清除, 重置状态 */
        if (g_safety_state.cleared) {
            g_safety_state.cleared = 0;
            g_safety_state.last_alarm = 0;
        }
    }
}

/**
 * @brief CMSIS RTOS V1 入口包装函数
 * @param argument 传递给任务的参数
 * @note  由 FreeRTOS 调度器调用，内部调用 Safety_Task
 */
void Safety_Task_Entry(void const * argument)
{
    Safety_Task(argument);
}

/*--------------------------- 公开API (供其他模块调用) ---------------------------*/

bool Safety_IsEmergency(void)
{
    return g_safety_state.emergency_active != 0;
}

uint32_t Safety_GetLastAlarm(void)
{
    return g_safety_state.last_alarm;
}

void Safety_ClearAlarm(void)
{
    /* 清除所有电机报警 */
    for (int i = 0; i < MOTOR_COUNT; i++) {
        YZ_Motor_ClearAlarm(g_motor_addr[i]);
    }
    g_safety_state.cleared = 1;
    g_safety_state.emergency_active = 0;
}

void Safety_EmergencyISR(void)
{
    /* 急停处理 (可在中断或任务上下文中调用) */
    g_safety_state.emergency_active = 1;

    /* 立即停止所有电机 */
    for (int i = 0; i < MOTOR_COUNT; i++) {
        YZ_Motor_Enable(g_motor_addr[i], false);
        YZ_Motor_MoveAbsolute(g_motor_addr[i], 0);
    }

    /* 设置报警标志 */
    g_safety_state.last_alarm |= 0x80000000;  /* 急停标志 */
}

void Safety_LimitISR(uint8_t motor_id)
{
    g_safety_state.limit_triggered = 1;

    /* 停止该电机 */
    if (motor_id > 0 && motor_id <= 4) {
        YZ_Motor_Enable(motor_id, false);
        YZ_Motor_MoveAbsolute(motor_id, 0);
    } else {
        /* 通用限位: 停止所有电机 */
        for (int i = 0; i < MOTOR_COUNT; i++) {
            YZ_Motor_Enable(g_motor_addr[i], false);
            YZ_Motor_MoveAbsolute(g_motor_addr[i], 0);
        }
    }
}
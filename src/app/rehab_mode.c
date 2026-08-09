/**
 * @file rehab_mode.c
 * @brief 康复运动模式控制实现
 */

#include "rehab_mode.h"
#include "safety_task.h"
#include "task_def.h"
#include <math.h>
#include "FreeRTOS.h"

/* 电机地址映射 */
const uint8_t g_motor_addr[MOTOR_COUNT] = {
    MOTOR_LEFT_HIP,
    MOTOR_LEFT_KNEE,
    MOTOR_RIGHT_HIP,
    MOTOR_RIGHT_KNEE
};

/* 康复上下文 */
static RehabContext_t g_rehab_ctx = {
    .mode = REHAB_MODE_PASSIVE,
    .swing_amplitude = 8192,      /* 默认1圈 */
    .swing_period_ms = 2000,      /* 默认2秒 */
    .is_running = 0,
    .is_paused = 0
};

/*--------------------------- 内部辅助函数 ---------------------------*/

/**
 * @brief 计算正弦摆动轨迹
 * @param time_ms 当前时间 (ms)
 * @param period_ms 周期 (ms)
 * @param amplitude 幅度 (脉冲数)
 * @return 位置值 (脉冲数)
 */
static int32_t CalcSwingTrajectory(uint32_t time_ms,
                                   uint16_t period_ms,
                                   uint16_t amplitude)
{
    float angle = (float)time_ms / period_ms * 2.0f * 3.1415926f;
    return (int32_t)(amplitude * sinf(angle));
}

/**
 * @brief 更新单个电机位置
 */
static void UpdateMotorPosition(uint8_t motor_idx, int32_t target_pos)
{
    if (motor_idx >= MOTOR_COUNT) return;

    uint8_t addr = g_motor_addr[motor_idx];
    g_rehab_ctx.target_position[motor_idx] = target_pos;

    YZ_Motor_MoveAbsolute(addr, target_pos);
}

/*--------------------------- 公开API实现 ---------------------------*/

void Rehab_Init(void)
{
    ModbusStatus_t ret;

    /* 初始化所有电机 */
    for (int i = 0; i < MOTOR_COUNT; i++) {
        ret = YZ_Motor_Init(g_motor_addr[i]);
        if (ret != MB_OK) {
            printf("Motor %d init failed: %d\r\n", g_motor_addr[i], ret);
        }

        ret = YZ_Motor_Enable(g_motor_addr[i], true);
        if (ret != MB_OK) {
            printf("Motor %d enable failed: %d\r\n", g_motor_addr[i], ret);
        }

        /* 读取初始位置 */
        int32_t pos;  /* ← 使用 int32_t 临时变量 */
        YZ_Motor_ReadPosition(g_motor_addr[i], &pos);
        g_rehab_ctx.current_angle[i] = (float)pos / MOTOR_ENCODER_RESOLUTION * 360.0f;
    }

    g_rehab_ctx.is_running = 0;
    g_rehab_ctx.is_paused = 0;
}

void Rehab_Task(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    uint32_t time_ms = 0;

    Rehab_Init();

    for (;;) {
        /* 等待下一个周期 */
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(REHAB_PERIOD_MS));
        time_ms += REHAB_PERIOD_MS;

        /* 检查安全状态 */
        if (Safety_IsEmergency()) {
            Rehab_EmergencyStop();
            continue;
        }

        /* 检查是否运行 */
        if (!g_rehab_ctx.is_running) {
            continue;
        }

        /* 检查暂停 */
        if (g_rehab_ctx.is_paused) {
            continue;
        }

        /* 根据不同模式执行控制 */
        switch (g_rehab_ctx.mode) {
            case REHAB_MODE_PASSIVE:
                /* 被动康复: 正弦摆动 */
                for (int i = 0; i < MOTOR_COUNT; i++) {
                    /* 左右腿相位差180度 */
                    uint32_t phase_offset = (i >= 2) ? g_rehab_ctx.swing_period_ms / 2 : 0;
                    uint32_t local_time = (time_ms + phase_offset) % g_rehab_ctx.swing_period_ms;

                    int32_t pos = CalcSwingTrajectory(local_time,
                                                     g_rehab_ctx.swing_period_ms,
                                                     g_rehab_ctx.swing_amplitude);
                    UpdateMotorPosition(i, pos);
                }
                break;

            case REHAB_MODE_ACTIVE_ASSIST:
                /* 主动助力: 检测患者用力, 辅助运动 */
                /* TODO: 实现阻抗控制算法 */
                break;

            case REHAB_MODE_RESISTANCE:
                /* 阻力训练: 电机施加反向扭矩 */
                /* TODO: 实现力矩控制 */
                break;

            case REHAB_MODE_FREE:
                /* 自由模式: 电机不介入 */
                break;

            default:
                break;
        }

        /* 读取电机状态 (用于上传) */
        MotorData_t motor_data;
        for (int i = 0; i < MOTOR_COUNT; i++) {
            YZ_Motor_ReadAllData(g_motor_addr[i], &motor_data);
            g_rehab_ctx.current_angle[i] = (float)motor_data.position /
                                           MOTOR_ENCODER_RESOLUTION * 360.0f;
        }

        /* 心跳LED指示 */
        static uint32_t last_heartbeat = 0;
        if (time_ms - last_heartbeat > LED_HEARTBEAT_MS) {
            // HAL_GPIO_TogglePin(LED0_GPIO_PORT, LED0_GPIO_PIN);
            last_heartbeat = time_ms;
        }
    }
}

void Rehab_SetMode(RehabMode_t mode)
{
    g_rehab_ctx.mode = mode;
}

void Rehab_SetSwingParams(uint16_t amplitude, uint16_t period_ms)
{
    if (amplitude > 0) {
        g_rehab_ctx.swing_amplitude = amplitude;
    }
    if (period_ms > 100) {
        g_rehab_ctx.swing_period_ms = period_ms;
    }
}

void Rehab_StartStop(bool start)
{
    g_rehab_ctx.is_running = start;

    if (!start) {
        /* 停止时, 电机回到零位 */
        for (int i = 0; i < MOTOR_COUNT; i++) {
            YZ_Motor_MoveAbsolute(g_motor_addr[i], 0);
        }
    }
}

void Rehab_PauseResume(bool pause)
{
    g_rehab_ctx.is_paused = pause;
}

RehabContext_t* Rehab_GetContext(void)
{
    return &g_rehab_ctx;
}

void Rehab_EmergencyStop(void)
{
    /* 急停: 立即停止所有电机 */
    for (int i = 0; i < MOTOR_COUNT; i++) {
        YZ_Motor_Enable(g_motor_addr[i], false);
        YZ_Motor_MoveAbsolute(g_motor_addr[i], 0);
    }

    g_rehab_ctx.is_running = 0;
}
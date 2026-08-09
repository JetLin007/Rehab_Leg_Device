/**
 * @file data_upload.h
 * @brief 数据上传任务头文件
 */

#ifndef __DATA_UPLOAD_H
#define __DATA_UPLOAD_H

#include "common.h"

/*--------------------------- 函数声明 ---------------------------*/

/**
 * @brief 数据上传任务入口
 * @param pvParameters 任务参数
 */
void DataUpload_Task(void *pvParameters);

/**
 * @brief 获取系统数据指针 (供Modbus TCP读取)
 * @return SystemData_t* 系统数据指针
 */
SystemData_t* DataUpload_GetSystemData(void);

/**
 * @brief 更新系统数据 (由其他任务调用)
 */
void DataUpload_UpdateData(void);

#endif /* __DATA_UPLOAD_H */
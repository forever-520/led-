/**
 ******************************************************************************
 * @file    CloudControl.h
 * @brief   云平台控制模块头文件（处理云平台下发的命令）
 ******************************************************************************
 */

#ifndef __CLOUDCONTROL_H
#define __CLOUDCONTROL_H

#include "esp8266.h"

/**
 * @brief  云控制模块初始化
 */
void CloudControl_Init(void);

/**
 * @brief  执行云平台命�?
 * @param  cmd: 云平台命令结构体
 */
void CloudControl_ExecuteCommand(CloudCommand_t *cmd);

/**
 * @brief  发送系统状态到云平�?
 */
void CloudControl_UploadStatus(void);

#endif /* __CLOUDCONTROL_H */


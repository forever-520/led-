/**
 ******************************************************************************
 * @file    VoiceControl.h
 * @brief   语音控制模块头文件
 * @note    处理SU03T语音模块发送的命令，调用系统控制函数
 ******************************************************************************
 */

#ifndef __VOICECONTROL_H
#define __VOICECONTROL_H

#include <stdint.h>

// ============================================================================
// 函数声明
// ============================================================================

/**
 * @brief  语音控制模块初始化
 */
void VoiceControl_Init(void);

/**
 * @brief  处理语音命令
 * @note   在主循环中调用，检查并执行语音命令
 */
void VoiceControl_Process(void);

/**
 * @brief  执行单个语音命令
 * @param  cmd: 语音命令代码（0x11-0x1B）
 */
void VoiceControl_ExecuteCommand(uint8_t cmd);

#endif /* __VOICECONTROL_H */

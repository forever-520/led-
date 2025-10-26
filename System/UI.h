/**
 ******************************************************************************
 * @file    UI.h
 * @brief   OLED显示界面管理模块头文件
 * @note    负责所有模式的OLED界面显示
 ******************************************************************************
 */

#ifndef __UI_H
#define __UI_H

#include "SystemMode.h"

/**
 * @brief  更新OLED主显示（根据当前模式自动选择界面）
 */
void UI_Update(void);

/**
 * @brief  显示手动/自动/远程主界面
 * @note   格式：
 *         第1行：Mode:Manual/Auto/Remote
 *         第2行：LED:M 80% T:25C
 *         第3行：L:75% H:60%
 *         第4行：Fan:ON Win:SHUT 或 Timer:05:30
 */
void UI_DisplayMainPage(void);

/**
 * @brief  显示定时设置界面（停止状态）
 * @note   格式：
 *         第1行：Timer Set
 *         第2行：Time:10min
 *         第3行：Action:LED_OFF
 *         第4行：[K2:Time K4:Act]
 */
void UI_DisplayTimerSet(void);

/**
 * @brief  显示定时运行界面
 * @note   格式：
 *         第1行：Timer Running
 *         第2行：Set:10min LED_OFF
 *         第3行：Left:06:30
 *         第4行：[K1:Stop] K3:RET
 */
void UI_DisplayTimerRunning(void);

/**
 * @brief  显示定时完成界面
 * @note   格式：
 *         第1行：Timer Finished
 *         第2行：Time Up!
 *         第3行：LED Closed
 *         第4行：[K1:OK] K3:RET
 */
void UI_DisplayTimerFinished(void);

/**
 * @brief  格式化显示时间
 * @param  seconds: 秒数
 * @param  buffer: 输出缓冲区（至少8字节）
 * @note   根据时间长度自动选择显示格式
 *         - 小于60秒：5sec
 *         - 小于3600秒：10min 或 5:30
 */
void UI_FormatTime(uint16_t seconds, char* buffer);

/**
 * @brief  获取定时动作名称字符串
 */
const char* UI_GetTimerActionName(TimerAction_t action);

#endif /* __UI_H */

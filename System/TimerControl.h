/**
 ******************************************************************************
 * @file    TimerControl.h
 * @brief   定时器控制模块头文件
 ******************************************************************************
 */

#ifndef __TIMERCONTROL_H
#define __TIMERCONTROL_H

#include <stdint.h>

/**
 * @brief  定时器控制模块初始化
 */
void TimerControl_Init(void);

/**
 * @brief  启动定时器
 * @note   根据当前preset_index设置倒计时时间
 */
void TimerControl_Start(void);

/**
 * @brief  停止定时器
 */
void TimerControl_Stop(void);

/**
 * @brief  重置定时器（从完成状态返回停止状态）
 */
void TimerControl_Reset(void);

/**
 * @brief  定时器倒计时处理（每秒调用一次）
 * @note   在main.c的1秒定时器中断中调用
 */
void TimerControl_Tick(void);

/**
 * @brief  执行定时动作
 * @note   定时器到达0时自动调用
 */
void TimerControl_ExecuteAction(void);

/**
 * @brief  定时器提醒（LED闪烁3次）
 */
void TimerControl_Alert(void);

#endif /* __TIMERCONTROL_H */

/**
 ******************************************************************************
 * @file    Timer.h
 * @brief   定时器计时功能驱动头文件
 * @note    提供时分秒计时功能，用于智能灯光系统的时间管理
 *          使用TIM2定时器，每秒产生一次中断更新时间
 ******************************************************************************
 */

#ifndef __TIMER_H
#define __TIMER_H

#include <stdint.h>

/**
 * @brief  初始化定时器用于计时功能
 * @param  无
 * @retval 无
 * @note   配置TIM2定时器，每秒产生一次中断
 *         初始时间为00:00:00
 */
void Timer_Init(void);

/**
 * @brief  获取当前计时的小时数
 * @param  无
 * @retval 小时数（0-23）
 * @note   采用24小时制
 */
uint8_t Timer_GetHour(void);

/**
 * @brief  获取当前计时的分钟数
 * @param  无
 * @retval 分钟数（0-59）
 */
uint8_t Timer_GetMinute(void);

/**
 * @brief  获取当前计时的秒数
 * @param  无
 * @retval 秒数（0-59）
 */
uint8_t Timer_GetSecond(void);

/**
 * @brief  设置当前时间
 * @param  hour: 小时（0-23）
 * @param  minute: 分钟（0-59）
 * @param  second: 秒（0-59）
 * @retval 无
 * @note   可用于手动校准时间或初始化时间
 */
void Timer_SetTime(uint8_t hour, uint8_t minute, uint8_t second);

/**
 * @brief  重置计时器为00:00:00
 * @param  无
 * @retval 无
 * @note   清除所有计时数据，重新从零开始计时
 */
void Timer_Reset(void);

#endif

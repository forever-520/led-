#ifndef __TIMER_H
#define __TIMER_H

#include <stdint.h>

/**
 * @brief  初始化定时器用于计时功能
 * @note   使用TIM2，每秒产生一次中断
 */
void Timer_Init(void);

/**
 * @brief  获取当前计时的小时数
 * @return 小时数（0-23）
 */
uint8_t Timer_GetHour(void);

/**
 * @brief  获取当前计时的分钟数
 * @return 分钟数（0-59）
 */
uint8_t Timer_GetMinute(void);

/**
 * @brief  获取当前计时的秒数
 * @return 秒数（0-59）
 */
uint8_t Timer_GetSecond(void);

/**
 * @brief  设置当前时间
 * @param  hour 小时（0-23）
 * @param  minute 分钟（0-59）
 * @param  second 秒（0-59）
 */
void Timer_SetTime(uint8_t hour, uint8_t minute, uint8_t second);

/**
 * @brief  重置计时器为00:00:00
 */
void Timer_Reset(void);

#endif

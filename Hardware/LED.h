/**
 ******************************************************************************
 * @file    LED.h
 * @brief   LED灯控制驱动头文件
 * @note    支持双色温LED控制（冷光+暖光）
 *          提供PWM调光功能，亮度可调范围0-100%
 *          支持多种灯光模式：纯冷光、纯暖光、混合光
 ******************************************************************************
 */

#ifndef __LED_H
#define __LED_H

#include "stm32f10x.h"

/**
 * @brief  LED工作模式枚举
 * @note   支持四种工作模式，适用于不同使用场景
 */
typedef enum {
    LED_OFF = 0,        // 关闭模式：两个LED都关闭（0%亮度）
    LED_COLD,           // 纯冷光模式：LED1=设定亮度%, LED2=0%（适合学习办公）
    LED_WARM,           // 纯暖光模式：LED1=0%, LED2=设定亮度%（适合休闲放松）
    LED_MIX             // 混合光模式：LED1=设定亮度%, LED2=设定亮度%（自然光）
} LEDMode_t;

/* ============================================================================
   基本开关控制函数（已弃用，建议使用PWM函数）
   ============================================================================ */

/**
 * @brief  初始化LED（开关模式）
 * @param  无
 * @retval 无
 * @note   配置LED引脚为推挽输出模式，仅支持开关控制
 *         此函数已弃用，建议使用LED_PWM_Init()
 */
void LED_Init(void);

/**
 * @brief  打开LED1
 * @param  无
 * @retval 无
 */
void LED1_ON(void);

/**
 * @brief  关闭LED1
 * @param  无
 * @retval 无
 */
void LED1_OFF(void);

/**
 * @brief  翻转LED1状态
 * @param  无
 * @retval 无
 */
void LED1_Turn(void);

/**
 * @brief  打开LED2
 * @param  无
 * @retval 无
 */
void LED2_ON(void);

/**
 * @brief  关闭LED2
 * @param  无
 * @retval 无
 */
void LED2_OFF(void);

/**
 * @brief  翻转LED2状态
 * @param  无
 * @retval 无
 */
void LED2_Turn(void);

/* ============================================================================
   PWM调光功能函数（推荐使用）
   ============================================================================ */

/**
 * @brief  初始化LED PWM调光功能
 * @param  无
 * @retval 无
 * @note   配置定时器PWM模式，支持双通道独立调光
 *         PWM频率一般设置为1kHz-10kHz，避免频闪
 */
void LED_PWM_Init(void);

/**
 * @brief  设置LED工作模式和亮度
 * @param  mode: LED工作模式（LED_OFF/LED_COLD/LED_WARM/LED_MIX）
 * @param  brightness: 亮度值（0-100，单位：%）
 * @retval 无
 * @note   根据不同模式自动配置两个LED的PWM占空比
 *         LED_COLD: 冷光亮度=brightness，暖光=0
 *         LED_WARM: 冷光=0，暖光亮度=brightness
 *         LED_MIX:  冷光亮度=brightness，暖光亮度=brightness
 */
void LED_SetMode(LEDMode_t mode, uint8_t brightness);

/**
 * @brief  设置LED亮度（不改变当前模式）
 * @param  brightness: 亮度值（0-100，单位：%）
 * @retval 无
 * @note   保持当前灯光模式，仅调整亮度
 */
void LED_SetBrightness(uint8_t brightness);

/**
 * @brief  获取当前LED工作模式
 * @param  无
 * @retval 当前LED模式（LED_OFF/LED_COLD/LED_WARM/LED_MIX）
 */
LEDMode_t LED_GetMode(void);

/**
 * @brief  获取当前LED亮度
 * @param  无
 * @retval 当前亮度值（0-100，单位：%）
 */
uint8_t LED_GetBrightness(void);

#endif

/**
 ******************************************************************************
 * @file    adc.h
 * @brief   ADC模数转换驱动头文件
 * @note    基于ALIENTEK战舰STM32开发板ADC代码修改
 *          支持多通道ADC采集，提供单次采集和平均值采集功能
 * @author  正点原子@ALIENTEK
 * @date    2012/9/7
 * @version V1.0
 ******************************************************************************
 * 本程序只供学习使用，未经作者许可，不得用于其它任何用途
 * 版权所有，盗版必究
 * Copyright(C) 广州市星翼电子科技有限公司 2009-2019
 * All rights reserved
 * 技术论坛: www.openedv.com
 ******************************************************************************
 */

#ifndef __ADC_H
#define __ADC_H
#include "sys.h"
#include "delay.h"

/**
 * @brief  初始化ADC模块
 * @param  无
 * @retval 无
 * @note   配置ADC时钟、采样时间和工作模式
 */
void Adc_Init(void);

/**
 * @brief  获取指定通道的ADC采样值
 * @param  ch: ADC通道号（0-17）
 * @retval ADC转换结果（0-4095，12位精度）
 * @note   单次采样，可能存在波动
 */
u16 Get_Adc(u8 ch);

/**
 * @brief  获取指定通道ADC采样的平均值
 * @param  ch: ADC通道号（0-17）
 * @param  times: 采样次数（建议5-20次）
 * @retval ADC转换结果的平均值（0-4095，12位精度）
 * @note   多次采样取平均，可有效滤除噪声干扰，提高精度
 */
u16 Get_Adc_Average(u8 ch, u8 times);

#endif 

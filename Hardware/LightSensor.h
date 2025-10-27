/**
 ******************************************************************************
 * @file    LightSensor.h
 * @brief   光敏电阻传感器驱动头文件
 * @note    通过ADC采集光敏电阻的模拟信号，测量环境光强度
 *          使用ADC1通道1（PA1引脚）进行采集
 *          光敏电阻阻值随光照强度变化：光强越强，阻值越小
 ******************************************************************************
 */

#ifndef __LIGHT_SENSOR_H
#define __LIGHT_SENSOR_H

#include "stm32f10x.h"

/**
 * @brief  初始化光敏电阻传感器
 * @param  无
 * @retval 无
 * @note   配置ADC1通道1（PA1引脚）用于采集光敏电阻信号
 *         内部会调用ADC初始化函数
 */
void LightSensor_Init(void);

/**
 * @brief  读取光强度ADC原始值
 * @param  无
 * @retval ADC转换值（0-4095，12位精度）
 * @note   值越大表示光强越强
 *         采用多次采样平均算法，提高测量精度
 */
uint16_t LightSensor_ReadRaw(void);

/**
 * @brief  读取光强度百分比
 * @param  无
 * @retval 光强百分比（0-100%）
 * @note   0%表示完全黑暗，100%表示最强光照
 *         内部将ADC值（0-4095）线性映射到0-100%
 */
uint8_t LightSensor_ReadPercent(void);

#endif

#ifndef __LIGHT_SENSOR_H
#define __LIGHT_SENSOR_H

#include "stm32f10x.h"

/**
 * @brief  初始化光敏电阻传感器
 * @note   使用ADC1_CH1（PA1）读取光强度
 */
void LightSensor_Init(void);

/**
 * @brief  读取光强度ADC原始值
 * @return ADC值（0-4095）
 * @note   值越大表示光强越强
 */
uint16_t LightSensor_ReadRaw(void);

/**
 * @brief  读取光强度百分比
 * @return 光强百分比（0-100%）
 * @note   0%表示完全黑暗，100%表示最强光
 */
uint8_t LightSensor_ReadPercent(void);

#endif

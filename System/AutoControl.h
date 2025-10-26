/**
 ******************************************************************************
 * @file    AutoControl.h
 * @brief   自动控制模块头文件（光照自适应、人体检测、温湿度控制）
 ******************************************************************************
 */

#ifndef __AUTOCONTROL_H
#define __AUTOCONTROL_H

#include <stdint.h>

/**
 * @brief  自动控制模块初始化
 */
void AutoControl_Init(void);

/**
 * @brief  自动控制主函数（在自动模式下周期调用）
 * @note   包含：光照自适应LED控制、人体检测、温湿度控制
 */
void AutoControl_Process(void);

/**
 * @brief  光照自适应LED控制
 * @note   根据光照强度自动调节LED亮度（5档）：
 *         0-20%:   100%亮度
 *         21-40%:  80%亮度
 *         41-60%:  60%亮度
 *         61-80%:  40%亮度
 *         81-100%: 20%亮度
 */
void AutoControl_LightAdaptive(void);

/**
 * @brief  人体检测控制
 * @note   检测到人：LED开启
 *         未检测到人5分钟：LED关闭
 */
void AutoControl_HumanDetection(void);

/**
 * @brief  温度控制风扇
 * @note   温度 > 28°C：风扇开启
 *         温度 < 26°C：风扇关闭
 */
void AutoControl_Temperature(void);

/**
 * @brief  湿度控制窗户
 * @note   湿度 > 70%：窗户打开
 *         湿度 < 60%：窗户关闭
 */
void AutoControl_Humidity(void);

#endif /* __AUTOCONTROL_H */

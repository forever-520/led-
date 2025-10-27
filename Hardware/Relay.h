/**
 ******************************************************************************
 * @file    Relay.h
 * @brief   四路继电器驱动头文件
 * @note    提供4路继电器的独立控制和批量控制功能
 *          可用于智能灯光系统中控制各种电器设备
 *          支持水泵、补光灯、风扇、加热器等应用场景
 ******************************************************************************
 */

#ifndef __RELAY_H
#define __RELAY_H

#include <stdint.h>

/**
 * @brief  继电器编号定义
 * @note   4路继电器分别对应不同的控制功能
 */
typedef enum {
    RELAY_1 = 0,    // 继电器1 - 可用于水泵控制
    RELAY_2 = 1,    // 继电器2 - 可用于补光灯控制
    RELAY_3 = 2,    // 继电器3 - 可用于风扇控制
    RELAY_4 = 3,    // 继电器4 - 可用于加热器控制
    RELAY_MAX = 4   // 继电器总数
} Relay_t;

/**
 * @brief  继电器状态定义
 * @note   RELAY_OFF表示继电器线圈断电，触点断开
 *         RELAY_ON表示继电器线圈通电，触点吸合
 */
typedef enum {
    RELAY_OFF = 0,  // 继电器关闭（断开）
    RELAY_ON  = 1   // 继电器开启（吸合）
} RelayState_t;

/**
 * @brief  初始化继电器模块
 * @param  无
 * @retval 无
 * @note   配置继电器控制引脚为输出模式，默认关闭所有继电器
 */
void Relay_Init(void);

/**
 * @brief  打开指定继电器
 * @param  relay: 继电器编号（RELAY_1 ~ RELAY_4）
 * @retval 无
 */
void Relay_On(Relay_t relay);

/**
 * @brief  关闭指定继电器
 * @param  relay: 继电器编号（RELAY_1 ~ RELAY_4）
 * @retval 无
 */
void Relay_Off(Relay_t relay);

/**
 * @brief  翻转指定继电器状态
 * @param  relay: 继电器编号（RELAY_1 ~ RELAY_4）
 * @retval 无
 * @note   如果继电器当前为开，则关闭；如果为关，则打开
 */
void Relay_Toggle(Relay_t relay);

/**
 * @brief  设置指定继电器状态
 * @param  relay: 继电器编号（RELAY_1 ~ RELAY_4）
 * @param  state: 继电器状态（RELAY_OFF 或 RELAY_ON）
 * @retval 无
 */
void Relay_Set(Relay_t relay, RelayState_t state);

/**
 * @brief  获取指定继电器当前状态
 * @param  relay: 继电器编号（RELAY_1 ~ RELAY_4）
 * @retval 继电器状态（RELAY_OFF 或 RELAY_ON）
 */
RelayState_t Relay_GetState(Relay_t relay);

/**
 * @brief  批量设置所有继电器状态
 * @param  mask: 位掩码，bit0-bit3分别对应RELAY_1-RELAY_4
 *               位为1表示打开，位为0表示关闭
 * @retval 无
 * @note   例如：mask=0x05（二进制0101）表示打开RELAY_1和RELAY_3
 */
void Relay_SetAll(uint8_t mask);

/**
 * @brief  获取所有继电器状态
 * @param  无
 * @retval 位掩码，bit0-bit3分别对应RELAY_1-RELAY_4的状态
 */
uint8_t Relay_GetAll(void);

/**
 * @brief  打开水泵继电器
 * @param  无
 * @retval 无
 * @note   控制RELAY_1
 */
void Relay_WaterPump_On(void);

/**
 * @brief  关闭水泵继电器
 * @param  无
 * @retval 无
 * @note   控制RELAY_1
 */
void Relay_WaterPump_Off(void);

/**
 * @brief  打开补光灯继电器
 * @param  无
 * @retval 无
 * @note   控制RELAY_2
 */
void Relay_Light_On(void);

/**
 * @brief  关闭补光灯继电器
 * @param  无
 * @retval 无
 * @note   控制RELAY_2
 */
void Relay_Light_Off(void);

/**
 * @brief  打开风扇继电器
 * @param  无
 * @retval 无
 * @note   控制RELAY_3
 */
void Relay_Fan_On(void);

/**
 * @brief  关闭风扇继电器
 * @param  无
 * @retval 无
 * @note   控制RELAY_3
 */
void Relay_Fan_Off(void);

/**
 * @brief  打开加热器继电器
 * @param  无
 * @retval 无
 * @note   控制RELAY_4
 */
void Relay_Heater_On(void);

/**
 * @brief  关闭加热器继电器
 * @param  无
 * @retval 无
 * @note   控制RELAY_4
 */
void Relay_Heater_Off(void);

/**
 * @brief  打开所有继电器
 * @param  无
 * @retval 无
 * @note   同时打开RELAY_1到RELAY_4
 */
void Relay_AllOn(void);

/**
 * @brief  关闭所有继电器
 * @param  无
 * @retval 无
 * @note   同时关闭RELAY_1到RELAY_4
 */
void Relay_AllOff(void);

#endif

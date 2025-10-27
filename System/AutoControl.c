/**
 ******************************************************************************
 * @file    AutoControl.c
 * @brief   自动控制模块实现
 * @note    实现智能灯光系统的自动控制逻辑
 *          根据环境传感器数据自动调节LED、风扇、窗户等设备
 *          包括：光照自适应、人体检测、温度控制、湿度控制
 ******************************************************************************
 */

#include "AutoControl.h"
#include "SystemMode.h"
#include "LED.h"
#include "Relay.h"
#include "StepperMotor.h"

// 无人计数阈值（5分钟 = 300秒，假设每秒调用一次Process函数）
#define NO_HUMAN_THRESHOLD  300

/**
 * @brief  自动控制模块初始化
 * @note   预留扩展接口，当前无需初始化操作
 * @retval 无
 */
void AutoControl_Init(void)
{
    // 预留扩展
}

/**
 * @brief  自动控制主函数（在自动模式下周期调用）
 * @note   在主循环中周期性调用，仅在自动模式下执行
 *         按顺序执行：人体检测 -> 光照自适应 -> 温度控制 -> 湿度控制
 * @retval 无
 */
void AutoControl_Process(void)
{
    // 检查是否处于自动模式
    if (g_system.system_mode != MODE_AUTO) {
        return;  // 非自动模式，不执行自动控制逻辑
    }

    // 执行各项自动控制功能
    AutoControl_HumanDetection();   // 人体检测控制LED开关
    AutoControl_LightAdaptive();    // 根据光照强度调节LED亮度
    AutoControl_Temperature();      // 根据温度控制风扇开关
    AutoControl_Humidity();         // 根据湿度控制窗户开关
}

/**
 * @brief  光照自适应LED控制
 * @note   根据环境光照强度自动调节LED亮度
 *         自动模式下，LED默认为冷暖混合模式，两个LED同步调整亮度
 *         亮度分为5档：100%、80%、60%、40%、20%
 *         光照越暗，LED亮度越高；光照越亮，LED亮度越低
 * @retval 无
 */
void AutoControl_LightAdaptive(void)
{
    uint8_t target_brightness = 100;  // 目标亮度

    // 根据光照强度百分比确定目标亮度（5档分级）
    if (g_system.light_percent <= 20) {
        target_brightness = 100;  // 环境很暗（0-20%），LED最亮
    } else if (g_system.light_percent <= 40) {
        target_brightness = 80;   // 环境较暗（20-40%），LED较亮
    } else if (g_system.light_percent <= 60) {
        target_brightness = 60;   // 环境适中（40-60%），LED中等亮度
    } else if (g_system.light_percent <= 80) {
        target_brightness = 40;   // 环境较亮（60-80%），LED较暗
    } else {
        target_brightness = 20;   // 环境很亮（80-100%），LED最暗
    }

    // 自动模式下，强制使用冷暖混合模式（两个LED同时工作）
    if (g_system.led_mode != LED_OFF) {
        g_system.led_mode = LED_MIX;              // 强制设置为冷暖混合模式
        g_system.led_brightness = target_brightness;  // 更新亮度
        LED_SetMode(g_system.led_mode, g_system.led_brightness);  // 应用到硬件
    }
}

/**
 * @brief  人体检测控制LED开关
 * @note   通过人体红外传感器检测是否有人
 *         检测到人：重置无人计数器，开启LED为冷暖混合模式（100%亮度）
 *         5分钟无人：自动关闭LED节能
 * @retval 无
 */
void AutoControl_HumanDetection(void)
{
    if (g_system.human_detected) {
        // 检测到人：重置计数器，开启LED
        g_system.no_human_counter = 0;  // 重置无人计数器

        // 如果LED是关闭状态，则自动打开
        if (g_system.led_mode == LED_OFF) {
            g_system.led_mode = LED_MIX;        // 设置为冷暖混合模式
            g_system.led_brightness = 100;      // 亮度设为最大
            LED_SetMode(g_system.led_mode, g_system.led_brightness);  // 更新硬件状态
        }
    } else {
        // 未检测到人：累加无人计数器
        g_system.no_human_counter++;

        // 检查是否达到无人阈值（5分钟 = 300秒）
        if (g_system.no_human_counter >= NO_HUMAN_THRESHOLD) {
            // 超过5分钟无人，自动关闭LED节能
            if (g_system.led_mode != LED_OFF) {
                g_system.led_mode = LED_OFF;
                LED_SetMode(LED_OFF, 0);
            }
            // 重置计数器到阈值，防止溢出
            g_system.no_human_counter = NO_HUMAN_THRESHOLD;
        }
    }
}

/**
 * @brief  温度控制风扇开关
 * @note   根据温度传感器数据自动控制风扇
 *         温度 > 28℃：开启风扇降温
 *         温度 < 26℃：关闭风扇
 *         26-28℃之间：保持当前状态（滞回控制，避免频繁开关）
 * @retval 无
 */
void AutoControl_Temperature(void)
{
    if (g_system.temperature > 28) {
        // 温度过高（超过28℃），开启风扇降温
        if (!g_system.fan_status) {  // 检查风扇是否已开启
            g_system.fan_status = 1;  // 设置风扇状态为开启
            Relay_Fan_On();           // 通过继电器打开风扇
        }
    } else if (g_system.temperature < 26) {
        // 温度适中（低于26℃），关闭风扇
        if (g_system.fan_status) {    // 检查风扇是否已关闭
            g_system.fan_status = 0;  // 设置风扇状态为关闭
            Relay_Fan_Off();          // 通过继电器关闭风扇
        }
    }
    // 26-28℃之间保持当前状态（滞回控制，避免温度在临界值附近时频繁开关）
}

/**
 * @brief  湿度控制窗户开关
 * @note   根据湿度传感器数据自动控制窗户
 *         湿度 > 70%：打开窗户通风除湿
 *         湿度 < 60%：关闭窗户
 *         60-70%之间：保持当前状态（滞回控制，避免频繁开关）
 * @retval 无
 */
void AutoControl_Humidity(void)
{
    if (g_system.humidity > 70) {
        // 湿度过高（超过70%），打开窗户通风除湿
        if (g_system.window_status == WINDOW_CLOSED) {  // 检查窗户是否已关闭
            g_system.window_status = WINDOW_OPENING;     // 设置为正在打开状态
            StepperMotor_RotateAngle(90, 3);             // 步进电机顺时针旋转90度打开窗户（速度3ms/步）
            g_system.window_status = WINDOW_OPEN;        // 设置为已打开状态
        }
    } else if (g_system.humidity < 60) {
        // 湿度适中（低于60%），关闭窗户
        if (g_system.window_status == WINDOW_OPEN) {    // 检查窗户是否已打开
            g_system.window_status = WINDOW_CLOSING;     // 设置为正在关闭状态
            StepperMotor_RotateAngle(-90, 3);            // 步进电机逆时针旋转90度关闭窗户
            g_system.window_status = WINDOW_CLOSED;      // 设置为已关闭状态
        }
    }
    // 60-70%之间保持当前状态（滞回控制，避免湿度在临界值附近时频繁开关）
}

/**
 ******************************************************************************
 * @file    AutoControl.c
 * @brief   自动控制模块实现
 ******************************************************************************
 */

#include "AutoControl.h"
#include "SystemMode.h"
#include "LED.h"
#include "Relay.h"
#include "StepperMotor.h"

// 无人计数阈值（5分钟 = 300秒，假设每秒调用一次）
#define NO_HUMAN_THRESHOLD  300

/**
 * @brief  自动控制模块初始化
 */
void AutoControl_Init(void)
{
    // 预留扩展
}

/**
 * @brief  自动控制主函数（在自动模式下周期调用）
 */
void AutoControl_Process(void)
{
    if (g_system.system_mode != MODE_AUTO) {
        return;  // 非自动模式，不执行自动控制
    }

    // 执行各项自动控制
    AutoControl_HumanDetection();
    AutoControl_LightAdaptive();
    AutoControl_Temperature();
    AutoControl_Humidity();
}

/**
 * @brief  光照自适应LED控制
 * @note   自动模式下，LED默认为冷暖混合模式
 *         两个LED同步调整亮度（5档）
 */
void AutoControl_LightAdaptive(void)
{
    uint8_t target_brightness = 100;

    // 根据光照强度确定目标亮度（5档）
    if (g_system.light_percent <= 20) {
        target_brightness = 100;  // 环境很暗，最亮
    } else if (g_system.light_percent <= 40) {
        target_brightness = 80;
    } else if (g_system.light_percent <= 60) {
        target_brightness = 60;
    } else if (g_system.light_percent <= 80) {
        target_brightness = 40;
    } else {
        target_brightness = 20;   // 环境很亮，最暗
    }

    // 自动模式下，强制使用冷暖混合模式（两个LED同时亮）
    if (g_system.led_mode != LED_OFF) {
        g_system.led_mode = LED_MIX;  // 强制为冷暖混合
        g_system.led_brightness = target_brightness;
        LED_SetMode(g_system.led_mode, g_system.led_brightness);
    }
}

/**
 * @brief  人体检测控制
 * @note   检测到人：开启LED为冷暖混合模式
 *         5分钟无人：关闭LED
 */
void AutoControl_HumanDetection(void)
{
    if (g_system.human_detected) {
        // 检测到人：重置计数器，开启LED为冷暖混合模式
        g_system.no_human_counter = 0;
        if (g_system.led_mode == LED_OFF) {
            g_system.led_mode = LED_MIX;  // 冷暖混合
            g_system.led_brightness = 100;
            LED_SetMode(g_system.led_mode, g_system.led_brightness);
        }
    } else {
        // 未检测到人：累加计数器
        g_system.no_human_counter++;
        if (g_system.no_human_counter >= NO_HUMAN_THRESHOLD) {
            // 超过5分钟无人，关闭LED
            if (g_system.led_mode != LED_OFF) {
                g_system.led_mode = LED_OFF;
                LED_SetMode(LED_OFF, 0);
            }
            // 重置计数器防止溢出
            g_system.no_human_counter = NO_HUMAN_THRESHOLD;
        }
    }
}

/**
 * @brief  温度控制风扇
 */
void AutoControl_Temperature(void)
{
    if (g_system.temperature > 28) {
        // 温度过高，开启风扇
        if (!g_system.fan_status) {
            g_system.fan_status = 1;
            Relay_Fan_On();
        }
    } else if (g_system.temperature < 26) {
        // 温度适中，关闭风扇
        if (g_system.fan_status) {
            g_system.fan_status = 0;
            Relay_Fan_Off();
        }
    }
    // 26-28度之间保持当前状态（滞回控制，避免频繁开关）
}

/**
 * @brief  湿度控制窗户
 */
void AutoControl_Humidity(void)
{
    if (g_system.humidity > 70) {
        // 湿度过高，打开窗户
        if (g_system.window_status == WINDOW_CLOSED) {
            g_system.window_status = WINDOW_OPENING;
            // 步进电机正转90度打开窗户（速度3ms/步）
            StepperMotor_RotateAngle(90, 3);
            g_system.window_status = WINDOW_OPEN;
        }
    } else if (g_system.humidity < 60) {
        // 湿度适中，关闭窗户
        if (g_system.window_status == WINDOW_OPEN) {
            g_system.window_status = WINDOW_CLOSING;
            // 步进电机反转90度关闭窗户
            StepperMotor_RotateAngle(-90, 3);
            g_system.window_status = WINDOW_CLOSED;
        }
    }
    // 60-70%之间保持当前状态（滞回控制）
}

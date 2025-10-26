/**
 ******************************************************************************
 * @file    SystemMode.c
 * @brief   智能灯光系统模式管理模块实现
 ******************************************************************************
 */

#include "SystemMode.h"
#include "LED.h"
#include "Relay.h"
#include "StepperMotor.h"
#include <string.h>

// ============================================================================
// 全局变量定义
// ============================================================================

SystemState_t g_system;  // 全局系统状态

// 定时器预设时间档位（9档，单位：秒）
const uint16_t TIMER_PRESETS[9] = {
    5,      // 档位0: 5秒（测试用）
    60,     // 档位1: 1分钟
    120,    // 档位2: 2分钟
    300,    // 档位3: 5分钟
    600,    // 档位4: 10分钟
    900,    // 档位5: 15分钟
    1800,   // 档位6: 30分钟
    2700,   // 档位7: 45分钟
    3600    // 档位8: 60分钟
};

// ============================================================================
// 函数实现
// ============================================================================

/**
 * @brief  初始化系统状态
 */
void SystemMode_Init(void)
{
    // 清零整个结构体
    memset(&g_system, 0, sizeof(SystemState_t));

    // 初始化默认值
    g_system.system_mode = MODE_MANUAL;
    g_system.remote_page = REMOTE_PAGE_MAIN;
    g_system.led_mode = LED_OFF;        // 上电LED关闭
    g_system.led_brightness = 0;        // 亮度为0
    g_system.fan_status = 0;
    g_system.window_status = WINDOW_CLOSED;
    g_system.no_human_counter = 0;

    // 定时器初始化
    g_system.timer.status = TIMER_STOPPED;
    g_system.timer.action = TIMER_ACTION_NONE;
    g_system.timer.preset_index = 4;  // 默认10分钟
    g_system.timer.remain_seconds = 0;

    // 云平台连接状态
    g_system.mqtt_connected = 0;

    // 确保LED硬件状态为关闭
    LED_SetMode(LED_OFF, 0);
}

/**
 * @brief  切换系统模式（循环切换）
 */
void SystemMode_SwitchNext(void)
{
    g_system.system_mode++;
    if (g_system.system_mode > MODE_REMOTE) {
        g_system.system_mode = MODE_MANUAL;
    }

    // 切换模式时，远程页面重置为主界面
    if (g_system.system_mode == MODE_REMOTE) {
        g_system.remote_page = REMOTE_PAGE_MAIN;
    }
}

/**
 * @brief  切换LED模式（循环切换：COLD→WARM→MIX→OFF→COLD）
 * @note   新设计：冷→暖→冷暖→关闭→冷
 */
void SystemMode_SwitchLED(void)
{
    switch (g_system.led_mode) {
        case LED_OFF:
            g_system.led_mode = LED_COLD;
            g_system.led_brightness = 100;
            break;
        case LED_COLD:
            g_system.led_mode = LED_WARM;
            break;
        case LED_WARM:
            g_system.led_mode = LED_MIX;
            break;
        case LED_MIX:
            g_system.led_mode = LED_OFF;
            g_system.led_brightness = 0;
            break;
    }

    // 更新LED硬件状态
    LED_SetMode(g_system.led_mode, g_system.led_brightness);
}

/**
 * @brief  增加LED亮度（+10%，最大100%）
 */
void SystemMode_IncreaseBrightness(void)
{
    // 如果LED关闭，不进行任何操作
    if (g_system.led_mode == LED_OFF) {
        return;
    }

    // 亮度递增10%，最大100%
    if (g_system.led_brightness < 100) {
        g_system.led_brightness += 10;
        if (g_system.led_brightness > 100) {
            g_system.led_brightness = 100;
        }
    }

    // 更新LED硬件状态
    LED_SetMode(g_system.led_mode, g_system.led_brightness);
}

/**
 * @brief  减少LED亮度（-10%，最小0%）
 */
void SystemMode_DecreaseBrightness(void)
{
    // 如果LED关闭，不进行任何操作
    if (g_system.led_mode == LED_OFF) {
        return;
    }

    // 亮度递减10%，最小0%
    if (g_system.led_brightness > 0) {
        if (g_system.led_brightness <= 10) {
            g_system.led_brightness = 0;
        } else {
            g_system.led_brightness -= 10;
        }
    }

    // 更新LED硬件状态
    LED_SetMode(g_system.led_mode, g_system.led_brightness);
}

/**
 * @brief  调节LED亮度（旧接口，兼容，+10%循环）
 */
void SystemMode_AdjustBrightness(void)
{
    // 兼容旧接口，调用新的增加亮度函数
    SystemMode_IncreaseBrightness();
}

/**
 * @brief  翻转风扇状态
 */
void SystemMode_ToggleFan(void)
{
    g_system.fan_status = !g_system.fan_status;

    if (g_system.fan_status) {
        Relay_Fan_On();
    } else {
        Relay_Fan_Off();
    }
}

/**
 * @brief  翻转窗户状态（关闭→打开，打开→关闭）
 * @note   关闭时：逆时针90度（开窗）
 *         打开时：顺时针90度（关窗）
 */
void SystemMode_ToggleWindow(void)
{
    if (g_system.window_status == WINDOW_CLOSED) {
        // 窗户关闭→打开（逆时针90度）
        g_system.window_status = WINDOW_OPENING;
        StepperMotor_RotateAngle(-90, 3);  // 逆时针90度
        g_system.window_status = WINDOW_OPEN;
    }
    else if (g_system.window_status == WINDOW_OPEN) {
        // 窗户打开→关闭（顺时针90度）
        g_system.window_status = WINDOW_CLOSING;
        StepperMotor_RotateAngle(90, 3);   // 顺时针90度
        g_system.window_status = WINDOW_CLOSED;
    }
}

/**
 * @brief  获取当前模式名称字符串
 */
const char* SystemMode_GetModeName(SystemMode_t mode)
{
    switch (mode) {
        case MODE_MANUAL: return "Manual";
        case MODE_AUTO:   return "Auto";
        case MODE_REMOTE: return "Remote";
        default:          return "Unknown";
    }
}

/**
 * @brief  获取LED模式名称字符串
 */
const char* SystemMode_GetLEDName(LEDMode_t mode)
{
    switch (mode) {
        case LED_OFF:  return "OFF";
        case LED_COLD: return "C";  // 冷光
        case LED_WARM: return "W";  // 暖光
        case LED_MIX:  return "M";  // 混合光
        default:       return "?";
    }
}

/**
 * @brief  获取窗户状态名称字符串
 */
const char* SystemMode_GetWindowName(WindowStatus_t status)
{
    switch (status) {
        case WINDOW_CLOSED:  return "SHUT";
        case WINDOW_OPENING: return "OPNG";
        case WINDOW_OPEN:    return "OPEN";
        case WINDOW_CLOSING: return "CLSG";
        default:             return "????";
    }
}

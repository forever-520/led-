/**
 ******************************************************************************
 * @file    SystemMode.c
 * @brief   智能灯光系统模式管理模块实现
 * @note    管理系统的三种工作模式（手动、自动、远程）
 *          维护全局系统状态变量，提供状态查询和控制接口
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

SystemState_t g_system;  // 全局系统状态结构体，保存所有设备状态和传感器数据

// 定时器预设时间档位（9档，单位：秒）
// 用户可以通过按键或远程控制选择不同的定时时长
const uint16_t TIMER_PRESETS[9] = {
    5,      // 档位0: 5秒（测试用，方便快速验证定时功能）
    60,     // 档位1: 1分钟
    120,    // 档位2: 2分钟
    300,    // 档位3: 5分钟
    600,    // 档位4: 10分钟（默认档位）
    900,    // 档位5: 15分钟
    1800,   // 档位6: 30分钟
    2700,   // 档位7: 45分钟
    3600    // 档位8: 60分钟（1小时）
};

// ============================================================================
// 函数实现
// ============================================================================

/**
 * @brief  初始化系统状态
 * @note   在系统启动时调用，初始化所有状态变量为默认值
 *         确保系统从安全的初始状态开始运行
 * @retval 无
 */
void SystemMode_Init(void)
{
    // 清零整个结构体（将所有字节设为0）
    memset(&g_system, 0, sizeof(SystemState_t));

    // 初始化系统模式和页面
    g_system.system_mode = MODE_MANUAL;         // 默认为手动模式
    g_system.remote_page = REMOTE_PAGE_MAIN;    // 远程模式初始页面为主界面

    // 初始化LED状态
    g_system.led_mode = LED_OFF;                // 上电时LED关闭（安全考虑）
    g_system.led_brightness = 0;                // 亮度为0

    // 初始化其他设备状态
    g_system.fan_status = 0;                    // 风扇关闭
    g_system.window_status = WINDOW_CLOSED;     // 窗户关闭
    g_system.no_human_counter = 0;              // 无人计数器清零

    // 定时器初始化
    g_system.timer.status = TIMER_STOPPED;      // 定时器停止状态
    g_system.timer.action = TIMER_ACTION_NONE;  // 默认动作：仅提醒
    g_system.timer.preset_index = 4;            // 默认档位4（10分钟）
    g_system.timer.remain_seconds = 0;          // 剩余时间为0

    // 云平台连接状态
    g_system.mqtt_connected = 0;                // 未连接云平台

    // 确保LED硬件状态与软件状态一致（关闭）
    LED_SetMode(LED_OFF, 0);
}

/**
 * @brief  切换系统模式（循环切换）
 * @note   按键K1按下时调用，循环切换三种模式：
 *         手动模式 -> 自动模式 -> 远程模式 -> 手动模式 -> ...
 * @retval 无
 */
void SystemMode_SwitchNext(void)
{
    g_system.system_mode++;  // 模式+1
    if (g_system.system_mode > MODE_REMOTE) {
        g_system.system_mode = MODE_MANUAL;  // 超过最大值，回到手动模式
    }

    // 切换到远程模式时，远程页面重置为主界面
    if (g_system.system_mode == MODE_REMOTE) {
        g_system.remote_page = REMOTE_PAGE_MAIN;
    }
}

/**
 * @brief  切换LED模式（循环切换）
 * @note   循环顺序：关闭 -> 冷光 -> 暖光 -> 混合光 -> 关闭 -> ...
 *         切换模式时保持当前亮度不变（除非关闭）
 * @retval 无
 */
void SystemMode_SwitchLED(void)
{
    switch (g_system.led_mode) {
        case LED_OFF:
            // 关闭 -> 冷光（100%亮度）
            g_system.led_mode = LED_COLD;
            g_system.led_brightness = 100;
            break;
        case LED_COLD:
            // 冷光 -> 暖光（保持当前亮度）
            g_system.led_mode = LED_WARM;
            break;
        case LED_WARM:
            // 暖光 -> 混合光（保持当前亮度）
            g_system.led_mode = LED_MIX;
            break;
        case LED_MIX:
            // 混合光 -> 关闭（亮度设为0）
            g_system.led_mode = LED_OFF;
            g_system.led_brightness = 0;
            break;
    }

    // 更新LED硬件状态（PWM输出）
    LED_SetMode(g_system.led_mode, g_system.led_brightness);
}

/**
 * @brief  增加LED亮度（+10%，最大100%）
 * @note   按键K2短按时调用，每次增加10%亮度
 *         如果LED已关闭，则不进行任何操作
 * @retval 无
 */
void SystemMode_IncreaseBrightness(void)
{
    // 如果LED关闭，不进行任何操作
    if (g_system.led_mode == LED_OFF) {
        return;
    }

    // 亮度递增10%，最大100%
    if (g_system.led_brightness < 100) {
        g_system.led_brightness += 10;  // 增加10%
        if (g_system.led_brightness > 100) {
            g_system.led_brightness = 100;  // 限制最大值
        }
    }

    // 更新LED硬件状态（PWM占空比）
    LED_SetMode(g_system.led_mode, g_system.led_brightness);
}

/**
 * @brief  减少LED亮度（-10%，最小0%）
 * @note   按键K3短按时调用，每次减少10%亮度
 *         如果LED已关闭，则不进行任何操作
 * @retval 无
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
            g_system.led_brightness = 0;  // 小于10%时直接设为0
        } else {
            g_system.led_brightness -= 10;  // 减少10%
        }
    }

    // 更新LED硬件状态（PWM占空比）
    LED_SetMode(g_system.led_mode, g_system.led_brightness);
}

/**
 * @brief  调节LED亮度（旧接口，兼容性保留）
 * @note   为了兼容旧代码，调用新的增加亮度函数
 *         建议使用IncreaseBrightness()或DecreaseBrightness()
 * @retval 无
 */
void SystemMode_AdjustBrightness(void)
{
    // 兼容旧接口，调用新的增加亮度函数
    SystemMode_IncreaseBrightness();
}

/**
 * @brief  翻转风扇状态（开/关切换）
 * @note   按键K4短按时调用，通过继电器控制风扇开关
 * @retval 无
 */
void SystemMode_ToggleFan(void)
{
    g_system.fan_status = !g_system.fan_status;  // 翻转风扇状态（0->1 或 1->0）

    if (g_system.fan_status) {
        Relay_Fan_On();   // 打开风扇
    } else {
        Relay_Fan_Off();  // 关闭风扇
    }
}

/**
 * @brief  翻转窗户状态（开/关切换）
 * @note   按键K4长按时调用，通过步进电机控制窗户开关
 *         关闭 -> 打开：逆时针旋转90度
 *         打开 -> 关闭：顺时针旋转90度
 * @retval 无
 */
void SystemMode_ToggleWindow(void)
{
    if (g_system.window_status == WINDOW_CLOSED) {
        // 窗户关闭 -> 打开（逆时针90度）
        g_system.window_status = WINDOW_OPENING;       // 设置为正在打开状态
        StepperMotor_RotateAngle(-90, 3);              // 逆时针旋转90度（速度3ms/步）
        g_system.window_status = WINDOW_OPEN;          // 设置为已打开状态
    }
    else if (g_system.window_status == WINDOW_OPEN) {
        // 窗户打开 -> 关闭（顺时针90度）
        g_system.window_status = WINDOW_CLOSING;       // 设置为正在关闭状态
        StepperMotor_RotateAngle(90, 3);               // 顺时针旋转90度（速度3ms/步）
        g_system.window_status = WINDOW_CLOSED;        // 设置为已关闭状态
    }
}

/**
 * @brief  获取当前系统模式名称字符串
 * @param  mode: 系统模式枚举值
 * @retval 模式名称字符串指针
 * @note   用于OLED显示和串口调试输出
 */
const char* SystemMode_GetModeName(SystemMode_t mode)
{
    switch (mode) {
        case MODE_MANUAL: return "Manual";   // 手动模式
        case MODE_AUTO:   return "Auto";     // 自动模式
        case MODE_REMOTE: return "Remote";   // 远程模式
        default:          return "Unknown";  // 未知模式
    }
}

/**
 * @brief  获取LED模式名称字符串
 * @param  mode: LED模式枚举值
 * @retval LED模式名称字符串指针（单字符缩写）
 * @note   用于OLED显示，使用单字符缩写节省显示空间
 */
const char* SystemMode_GetLEDName(LEDMode_t mode)
{
    switch (mode) {
        case LED_OFF:  return "OFF";  // 关闭
        case LED_COLD: return "C";    // 冷光（Cold）
        case LED_WARM: return "W";    // 暖光（Warm）
        case LED_MIX:  return "M";    // 混合光（Mix）
        default:       return "?";    // 未知模式
    }
}

/**
 * @brief  获取窗户状态名称字符串
 * @param  status: 窗户状态枚举值
 * @retval 窗户状态名称字符串指针（4字符缩写）
 * @note   用于OLED显示，使用4字符缩写节省显示空间
 */
const char* SystemMode_GetWindowName(WindowStatus_t status)
{
    switch (status) {
        case WINDOW_CLOSED:  return "SHUT";  // 已关闭（Shut）
        case WINDOW_OPENING: return "OPNG";  // 正在打开（Opening）
        case WINDOW_OPEN:    return "OPEN";  // 已打开（Open）
        case WINDOW_CLOSING: return "CLSG";  // 正在关闭（Closing）
        default:             return "????";  // 未知状态
    }
}

/**
 ******************************************************************************
 * @file    SystemMode.h
 * @brief   智能灯光系统模式管理模块头文�?
 * @note    定义系统工作模式、LED模式、定时器等数据结�?
 ******************************************************************************
 */

#ifndef __SYSTEMMODE_H
#define __SYSTEMMODE_H

#include <stdint.h>
#include "LED.h"  // 引用LED.h中已定义的LEDMode_t枚举

// ============================================================================
// 系统模式枚举
// ============================================================================

/**
 * @brief  系统工作模式
 */
typedef enum {
    MODE_MANUAL = 0,    // �ֶ�ģʽ�����ذ�������
    MODE_AUTO,          // �Զ�ģʽ���������Զ�����
    MODE_REMOTE         // Զ��ģʽ����ƽ̨/С�������
} SystemMode_t;

/**
 * @brief  窗户状�?
 */
typedef enum {
    WINDOW_CLOSED = 0,  // 完全关闭
    WINDOW_OPENING,     // 正在打开
    WINDOW_OPEN,        // 完全打开
    WINDOW_CLOSING      // 正在关闭
} WindowStatus_t;

// ============================================================================
// 定时器相关枚举和结构�?
// ============================================================================

/**
 * @brief  定时器状�?
 */
typedef enum {
    TIMER_STOPPED = 0,      // 停止状�?
    TIMER_RUNNING,          // 运行�?
    TIMER_FINISHED          // 倒计时完�?
} TimerStatus_t;

/**
 * @brief  定时动作类型
 */
typedef enum {
    TIMER_ACTION_NONE = 0,       // 仅提醒（OLED闪烁�?
    TIMER_ACTION_LED_OFF,        // 关闭LED
    TIMER_ACTION_FAN_OFF,        // 关闭风扇
    TIMER_ACTION_WINDOW_CLOSE,   // 关闭窗户
    TIMER_ACTION_ALL_OFF,        // 关闭所有设�?
    TIMER_ACTION_LED_ON,         // 打开LED（混合模�?00%�?
    TIMER_ACTION_FAN_ON,         // 打开风扇
    TIMER_ACTION_WINDOW_OPEN,    // 打开窗户
    TIMER_ACTION_ALL_ON          // 打开所有设�?
} TimerAction_t;

/**
 * @brief  定时器数据结�?
 */
typedef struct {
    TimerStatus_t status;        // 定时器状�?
    TimerAction_t action;        // 定时动作
    uint8_t preset_index;        // 当前选择的档位索引（0-8�?
    uint16_t remain_seconds;     // 剩余秒数
} TimerMode_t;

/**
 * @brief  远程模式页面状�?
 */
typedef enum {
    REMOTE_PAGE_MAIN = 0,        // 远程主界�?
    REMOTE_PAGE_TIMER            // 定时设置界面
} RemotePage_t;

// ============================================================================
// 全局系统状态结构体
// ============================================================================

/**
 * @brief  系统全局状�?
 */
typedef struct {
    // 系统状�?
    SystemMode_t system_mode;        // 当前系统模式
    RemotePage_t remote_page;        // 远程模式当前页面

    // LED状�?
    LEDMode_t led_mode;              // LED模式
    uint8_t led_brightness;          // LED亮度�?-100�?

    // 传感器数�?
    uint8_t temperature;             // 温度（°C�?
    uint8_t humidity;                // 湿度�?�?
    uint8_t light_percent;           // 光强�?�?
    uint8_t human_detected;          // 人体检测（0/1�?

    // 执行器状�?
    uint8_t fan_status;              // 风扇状态（0=关，1=开�?
    WindowStatus_t window_status;    // 窗户状�?

    // 自动模式计数�?
    uint16_t no_human_counter;       // 无人检测计数（秒）

    // 定时�?
    TimerMode_t timer;               // 定时器状�?

    // 云平台连�?
    uint8_t mqtt_connected;          // MQTT连接状态（0/1/2�?
} SystemState_t;

// ============================================================================
// 全局变量声明（在SystemMode.c中定义）
// ============================================================================

extern SystemState_t g_system;       // 全局系统状�?

// ============================================================================
// 时间档位常量
// ============================================================================

// 定时器预设时间档位（9档，单位：秒�?
extern const uint16_t TIMER_PRESETS[9];

// ============================================================================
// 函数声明
// ============================================================================

/**
 * @brief  初始化系统状�?
 */
void SystemMode_Init(void);

/**
 * @brief  切换系统模式
 */
void SystemMode_SwitchNext(void);

/**
 * @brief  切换LED模式（冷→暖→冷暖→关闭→冷�?
 */
void SystemMode_SwitchLED(void);

/**
 * @brief  增加LED亮度�?10%，最�?00%�?
 */
void SystemMode_IncreaseBrightness(void);

/**
 * @brief  减少LED亮度�?10%，最�?%�?
 */
void SystemMode_DecreaseBrightness(void);

/**
 * @brief  调节LED亮度（旧接口，兼容，+10%循环�?
 */
void SystemMode_AdjustBrightness(void);

/**
 * @brief  翻转风扇状�?
 */
void SystemMode_ToggleFan(void);

/**
 * @brief  翻转窗户状态（关闭→打开，打开→关闭）
 */
void SystemMode_ToggleWindow(void);

/**
 * @brief  获取当前模式名称字符�?
 */
const char* SystemMode_GetModeName(SystemMode_t mode);

/**
 * @brief  获取LED模式名称字符�?
 */
const char* SystemMode_GetLEDName(LEDMode_t mode);

/**
 * @brief  获取窗户状态名称字符串
 */
const char* SystemMode_GetWindowName(WindowStatus_t status);

#endif /* __SYSTEMMODE_H */



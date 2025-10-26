/**
 ******************************************************************************
 * @file    UI.c
 * @brief   OLED显示界面管理模块实现
 ******************************************************************************
 */

#include "UI.h"
#include "SystemMode.h"
#include "OLED.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief  更新OLED主显示（根据当前模式自动选择界面）
 */
void UI_Update(void)
{
    // 在远程模式下，根据页面状态选择界面
    if (g_system.system_mode == MODE_REMOTE && g_system.remote_page == REMOTE_PAGE_TIMER) {
        // 定时设置界面
        if (g_system.timer.status == TIMER_STOPPED) {
            UI_DisplayTimerSet();
        } else if (g_system.timer.status == TIMER_RUNNING) {
            UI_DisplayTimerRunning();
        } else if (g_system.timer.status == TIMER_FINISHED) {
            UI_DisplayTimerFinished();
        }
    } else {
        // 其他情况显示主界面
        UI_DisplayMainPage();
    }
}

/**
 * @brief  显示手动/自动/远程主界面
 */
void UI_DisplayMainPage(void)
{
    char buffer[20];

    // 第1行：Mode:Manual/Auto/Remote
    OLED_ShowString(1, 1, "Mode:");
    sprintf(buffer, "%-7s", SystemMode_GetModeName(g_system.system_mode));
    OLED_ShowString(1, 6, buffer);

    // 第2行：LED:M 80% T:25C
    OLED_ShowString(2, 1, "LED:");
    if (g_system.led_mode == LED_OFF) {
        OLED_ShowString(2, 5, "OFF --");
    } else {
        sprintf(buffer, "%s %3d%%",
                SystemMode_GetLEDName(g_system.led_mode),
                g_system.led_brightness);
        OLED_ShowString(2, 5, buffer);
    }
    sprintf(buffer, " T:%2dC", g_system.temperature);
    OLED_ShowString(2, 11, buffer);

    // 第3行：L:75% H:60%
    sprintf(buffer, "L:%3d%% H:%2d%%", g_system.light_percent, g_system.humidity);
    OLED_ShowString(3, 1, buffer);

    // 第4行：Fan:ON Win:SHUT 或 Timer:05:30
    if (g_system.timer.status == TIMER_RUNNING) {
        // 定时器运行时，显示剩余时间
        OLED_ShowString(4, 1, "Timer:");
        UI_FormatTime(g_system.timer.remain_seconds, buffer);
        sprintf(buffer + strlen(buffer), "       ");  // 填充空格清除旧内容
        OLED_ShowString(4, 7, buffer);
    } else {
        // 正常显示风扇和窗户状态
        sprintf(buffer, "Fan:%-3s Win:%-4s",
                g_system.fan_status ? "ON" : "OFF",
                SystemMode_GetWindowName(g_system.window_status));
        OLED_ShowString(4, 1, buffer);
    }
}

/**
 * @brief  显示定时设置界面（停止状态）
 */
void UI_DisplayTimerSet(void)
{
    char buffer[20];

    // 第1行：Timer Set
    OLED_ShowString(1, 1, "Timer Set       ");

    // 第2行：Time:10min
    uint16_t seconds = TIMER_PRESETS[g_system.timer.preset_index];
    char time_str[10];
    UI_FormatTime(seconds, time_str);
    sprintf(buffer, "Time:%-10s  ", time_str);  // 整行显示，后面填充空格
    OLED_ShowString(2, 1, buffer);

    // 第3行：Action:LED_OFF
    OLED_ShowString(3, 1, "Action:");
    sprintf(buffer, "%-8s", UI_GetTimerActionName(g_system.timer.action));
    OLED_ShowString(3, 8, buffer);

    // 第4行：[K2:+/- K4:Act]
    OLED_ShowString(4, 1, "[K2:+/- K4:Act] ");
}

/**
 * @brief  显示定时运行界面
 */
void UI_DisplayTimerRunning(void)
{
    char buffer[20];

    // 第1行：Timer Running
    OLED_ShowString(1, 1, "Timer Running   ");

    // 第2行：Set:10min LED_OFF
    uint16_t set_seconds = TIMER_PRESETS[g_system.timer.preset_index];
    char time_str[10];
    UI_FormatTime(set_seconds, time_str);
    sprintf(buffer, "Set:%-5s %-6s", time_str, UI_GetTimerActionName(g_system.timer.action));
    OLED_ShowString(2, 1, buffer);

    // 第3行：Left:06:30
    OLED_ShowString(3, 1, "Left:");
    UI_FormatTime(g_system.timer.remain_seconds, buffer);
    sprintf(buffer, "%-10s", buffer);  // 左对齐，填充10个字符宽度
    OLED_ShowString(3, 6, buffer);

    // 第4行：[K1:Stop] K3:RET
    OLED_ShowString(4, 1, "[K1:Stop] K3:RET");
}

/**
 * @brief  显示定时完成界面
 */
void UI_DisplayTimerFinished(void)
{
    char buffer[20];

    // 第1行：Timer Finished
    OLED_ShowString(1, 1, "Timer Finished  ");

    // 第2行：Time Up!
    OLED_ShowString(2, 1, "Time Up!        ");

    // 第3行：显示执行的动作
    const char* action_result = "";
    switch (g_system.timer.action) {
        case TIMER_ACTION_NONE:         action_result = "Reminder!"; break;
        case TIMER_ACTION_LED_OFF:      action_result = "LED Closed"; break;
        case TIMER_ACTION_FAN_OFF:      action_result = "Fan Closed"; break;
        case TIMER_ACTION_WINDOW_CLOSE: action_result = "Win Closed"; break;
        case TIMER_ACTION_ALL_OFF:      action_result = "All Closed"; break;
        case TIMER_ACTION_LED_ON:       action_result = "LED Opened"; break;
        case TIMER_ACTION_FAN_ON:       action_result = "Fan Opened"; break;
        case TIMER_ACTION_WINDOW_OPEN:  action_result = "Win Opened"; break;
        case TIMER_ACTION_ALL_ON:       action_result = "All Opened"; break;
    }
    sprintf(buffer, "%-16s", action_result);
    OLED_ShowString(3, 1, buffer);

    // 第4行：[K1:OK] K3:RET
    OLED_ShowString(4, 1, "[K1:OK] K3:RET  ");
}

/**
 * @brief  格式化显示时间
 * @param  seconds: 秒数
 * @param  buffer: 输出缓冲区（至少8字节）
 */
void UI_FormatTime(uint16_t seconds, char* buffer)
{
    if (seconds < 60) {
        // 小于1分钟：显示秒 "5sec"
        sprintf(buffer, "%dsec", seconds);
    } else if (seconds % 60 == 0) {
        // 整分钟：显示分钟 "10min"
        sprintf(buffer, "%dmin", seconds / 60);
    } else {
        // 非整分钟：显示分:秒 "5:30"
        uint16_t minutes = seconds / 60;
        uint16_t secs = seconds % 60;
        sprintf(buffer, "%d:%02d", minutes, secs);
    }
}

/**
 * @brief  获取定时动作名称字符串
 */
const char* UI_GetTimerActionName(TimerAction_t action)
{
    switch (action) {
        case TIMER_ACTION_NONE:         return "REMIND";
        case TIMER_ACTION_LED_OFF:      return "LED_OFF";
        case TIMER_ACTION_FAN_OFF:      return "FAN_OFF";
        case TIMER_ACTION_WINDOW_CLOSE: return "WIN_CLS";
        case TIMER_ACTION_ALL_OFF:      return "ALL_OFF";
        case TIMER_ACTION_LED_ON:       return "LED_ON";
        case TIMER_ACTION_FAN_ON:       return "FAN_ON";
        case TIMER_ACTION_WINDOW_OPEN:  return "WIN_OPN";
        case TIMER_ACTION_ALL_ON:       return "ALL_ON";
        default:                        return "UNKNOWN";
    }
}

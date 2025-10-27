/**
 ******************************************************************************
 * @file    UI.c
 * @brief   OLED显示界面管理模块实现
 * @note    负责管理OLED显示内容，根据系统状态自动切换界面
 *          包括主界面、定时设置界面、定时运行界面、定时完成界面
 ******************************************************************************
 */

#include "UI.h"
#include "SystemMode.h"
#include "OLED.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief  更新OLED主显示（根据当前模式和状态自动选择界面）
 * @note   在主循环中周期性调用，根据系统模式和定时器状态选择显示内容
 *         远程模式+定时页面：显示定时相关界面
 *         其他情况：显示主界面（传感器数据和设备状态）
 * @retval 无
 */
void UI_Update(void)
{
    // 在远程模式下，根据页面状态选择界面
    if (g_system.system_mode == MODE_REMOTE && g_system.remote_page == REMOTE_PAGE_TIMER) {
        // 定时设置相关界面（根据定时器状态选择）
        if (g_system.timer.status == TIMER_STOPPED) {
            UI_DisplayTimerSet();       // 定时设置界面（停止状态）
        } else if (g_system.timer.status == TIMER_RUNNING) {
            UI_DisplayTimerRunning();   // 定时运行界面（倒计时中）
        } else if (g_system.timer.status == TIMER_FINISHED) {
            UI_DisplayTimerFinished();  // 定时完成界面（时间到）
        }
    } else {
        // 其他情况显示主界面（手动/自动/远程主页面）
        UI_DisplayMainPage();
    }
}

/**
 * @brief  显示主界面（手动/自动/远程模式通用）
 * @note   OLED显示4行内容：
 *         第1行：系统模式（Mode:Manual/Auto/Remote）
 *         第2行：LED状态和温度（LED:M 80% T:25C）
 *         第3行：光照和湿度（L:75% H:60%）
 *         第4行：风扇和窗户状态（Fan:ON Win:SHUT）或定时器倒计时（Timer:05:30）
 * @retval 无
 */
void UI_DisplayMainPage(void)
{
    char buffer[20];  // 临时缓冲区，用于格式化字符串

    // 第1行：Mode:Manual/Auto/Remote
    OLED_ShowString(1, 1, "Mode:");  // 显示固定文本
    sprintf(buffer, "%-7s", SystemMode_GetModeName(g_system.system_mode));  // 格式化模式名称（左对齐7字符）
    OLED_ShowString(1, 6, buffer);   // 显示模式名称

    // 第2行：LED:M 80% T:25C
    OLED_ShowString(2, 1, "LED:");   // 显示固定文本
    if (g_system.led_mode == LED_OFF) {
        OLED_ShowString(2, 5, "OFF --");  // LED关闭时显示"OFF --"
    } else {
        // LED开启时显示模式和亮度
        sprintf(buffer, "%s %3d%%",
                SystemMode_GetLEDName(g_system.led_mode),  // LED模式（C/W/M）
                g_system.led_brightness);                  // 亮度百分比
        OLED_ShowString(2, 5, buffer);
    }
    sprintf(buffer, " T:%2dC", g_system.temperature);  // 温度（摄氏度）
    OLED_ShowString(2, 11, buffer);

    // 第3行：L:75% H:60%
    sprintf(buffer, "L:%3d%% H:%2d%%",
            g_system.light_percent,  // 光照强度百分比
            g_system.humidity);      // 湿度百分比
    OLED_ShowString(3, 1, buffer);

    // 第4行：Fan:ON Win:SHUT 或 Timer:05:30
    if (g_system.timer.status == TIMER_RUNNING) {
        // 定时器运行时，显示剩余时间
        OLED_ShowString(4, 1, "Timer:");
        UI_FormatTime(g_system.timer.remain_seconds, buffer);  // 格式化倒计时时间
        sprintf(buffer + strlen(buffer), "       ");           // 填充空格清除旧内容
        OLED_ShowString(4, 7, buffer);
    } else {
        // 正常显示风扇和窗户状态
        sprintf(buffer, "Fan:%-3s Win:%-4s",
                g_system.fan_status ? "ON" : "OFF",                   // 风扇状态（ON/OFF）
                SystemMode_GetWindowName(g_system.window_status));    // 窗户状态（SHUT/OPEN等）
        OLED_ShowString(4, 1, buffer);
    }
}

/**
 * @brief  显示定时设置界面（停止状态）
 * @note   OLED显示4行内容：
 *         第1行：Timer Set
 *         第2行：Time:10min（显示预设时间）
 *         第3行：Action:LED_OFF（显示预设动作）
 *         第4行：[K2:+/- K4:Act]（按键操作提示）
 * @retval 无
 */
void UI_DisplayTimerSet(void)
{
    char buffer[20];  // 临时缓冲区

    // 第1行：Timer Set
    OLED_ShowString(1, 1, "Timer Set       ");  // 显示标题，空格清除旧内容

    // 第2行：Time:10min
    uint16_t seconds = TIMER_PRESETS[g_system.timer.preset_index];  // 获取预设时间（秒）
    char time_str[10];
    UI_FormatTime(seconds, time_str);  // 格式化时间显示
    sprintf(buffer, "Time:%-10s  ", time_str);  // 整行显示，后面填充空格
    OLED_ShowString(2, 1, buffer);

    // 第3行：Action:LED_OFF
    OLED_ShowString(3, 1, "Action:");  // 显示固定文本
    sprintf(buffer, "%-8s", UI_GetTimerActionName(g_system.timer.action));  // 获取动作名称
    OLED_ShowString(3, 8, buffer);

    // 第4行：[K2:+/- K4:Act]（按键操作提示）
    OLED_ShowString(4, 1, "[K2:+/- K4:Act] ");
}

/**
 * @brief  显示定时运行界面（运行状态）
 * @note   OLED显示4行内容：
 *         第1行：Timer Running
 *         第2行：Set:10min LED_OFF（显示设定时间和动作）
 *         第3行：Left:06:30（显示剩余时间）
 *         第4行：[K1:Stop] K3:RET（按键操作提示）
 * @retval 无
 */
void UI_DisplayTimerRunning(void)
{
    char buffer[20];  // 临时缓冲区

    // 第1行：Timer Running
    OLED_ShowString(1, 1, "Timer Running   ");  // 显示标题，空格清除旧内容

    // 第2行：Set:10min LED_OFF（显示设定的时间和动作）
    uint16_t set_seconds = TIMER_PRESETS[g_system.timer.preset_index];  // 获取设定时间
    char time_str[10];
    UI_FormatTime(set_seconds, time_str);  // 格式化时间显示
    sprintf(buffer, "Set:%-5s %-6s", time_str, UI_GetTimerActionName(g_system.timer.action));
    OLED_ShowString(2, 1, buffer);

    // 第3行：Left:06:30（显示剩余时间）
    OLED_ShowString(3, 1, "Left:");  // 显示固定文本
    UI_FormatTime(g_system.timer.remain_seconds, buffer);  // 格式化剩余时间
    sprintf(buffer, "%-10s", buffer);  // 左对齐，填充10个字符宽度
    OLED_ShowString(3, 6, buffer);

    // 第4行：[K1:Stop] K3:RET（按键操作提示）
    OLED_ShowString(4, 1, "[K1:Stop] K3:RET");
}

/**
 * @brief  显示定时完成界面（完成状态）
 * @note   OLED显示4行内容：
 *         第1行：Timer Finished
 *         第2行：Time Up!
 *         第3行：LED Closed（显示执行的动作结果）
 *         第4行：[K1:OK] K3:RET（按键操作提示）
 * @retval 无
 */
void UI_DisplayTimerFinished(void)
{
    char buffer[20];  // 临时缓冲区

    // 第1行：Timer Finished
    OLED_ShowString(1, 1, "Timer Finished  ");  // 显示标题，空格清除旧内容

    // 第2行：Time Up!
    OLED_ShowString(2, 1, "Time Up!        ");  // 显示时间到提示

    // 第3行：显示执行的动作结果
    const char* action_result = "";
    switch (g_system.timer.action) {
        case TIMER_ACTION_NONE:         action_result = "Reminder!"; break;    // 仅提醒
        case TIMER_ACTION_LED_OFF:      action_result = "LED Closed"; break;   // LED已关闭
        case TIMER_ACTION_FAN_OFF:      action_result = "Fan Closed"; break;   // 风扇已关闭
        case TIMER_ACTION_WINDOW_CLOSE: action_result = "Win Closed"; break;   // 窗户已关闭
        case TIMER_ACTION_ALL_OFF:      action_result = "All Closed"; break;   // 全部已关闭
        case TIMER_ACTION_LED_ON:       action_result = "LED Opened"; break;   // LED已打开
        case TIMER_ACTION_FAN_ON:       action_result = "Fan Opened"; break;   // 风扇已打开
        case TIMER_ACTION_WINDOW_OPEN:  action_result = "Win Opened"; break;   // 窗户已打开
        case TIMER_ACTION_ALL_ON:       action_result = "All Opened"; break;   // 全部已打开
    }
    sprintf(buffer, "%-16s", action_result);  // 左对齐，填充16字符（整行）
    OLED_ShowString(3, 1, buffer);

    // 第4行：[K1:OK] K3:RET（按键操作提示）
    OLED_ShowString(4, 1, "[K1:OK] K3:RET  ");
}

/**
 * @brief  格式化显示时间
 * @param  seconds: 秒数
 * @param  buffer: 输出缓冲区（至少8字节）
 * @note   根据秒数自动选择显示格式：
 *         小于60秒：显示秒数（5sec）
 *         整分钟：显示分钟（10min）
 *         非整分钟：显示分:秒（5:30）
 * @retval 无
 */
void UI_FormatTime(uint16_t seconds, char* buffer)
{
    if (seconds < 60) {
        // 小于1分钟：显示秒数 "5sec"
        sprintf(buffer, "%dsec", seconds);
    } else if (seconds % 60 == 0) {
        // 整分钟：显示分钟 "10min"
        sprintf(buffer, "%dmin", seconds / 60);
    } else {
        // 非整分钟：显示分:秒格式 "5:30"
        uint16_t minutes = seconds / 60;  // 计算分钟数
        uint16_t secs = seconds % 60;     // 计算剩余秒数
        sprintf(buffer, "%d:%02d", minutes, secs);  // 格式化输出（秒数补零）
    }
}

/**
 * @brief  获取定时动作名称字符串
 * @param  action: 定时动作枚举值
 * @retval 动作名称字符串指针（用于OLED显示）
 * @note   返回8字符以内的缩写名称，节省OLED显示空间
 */
const char* UI_GetTimerActionName(TimerAction_t action)
{
    switch (action) {
        case TIMER_ACTION_NONE:         return "REMIND";   // 仅提醒
        case TIMER_ACTION_LED_OFF:      return "LED_OFF";  // 关闭LED
        case TIMER_ACTION_FAN_OFF:      return "FAN_OFF";  // 关闭风扇
        case TIMER_ACTION_WINDOW_CLOSE: return "WIN_CLS";  // 关闭窗户
        case TIMER_ACTION_ALL_OFF:      return "ALL_OFF";  // 关闭所有
        case TIMER_ACTION_LED_ON:       return "LED_ON";   // 打开LED
        case TIMER_ACTION_FAN_ON:       return "FAN_ON";   // 打开风扇
        case TIMER_ACTION_WINDOW_OPEN:  return "WIN_OPN";  // 打开窗户
        case TIMER_ACTION_ALL_ON:       return "ALL_ON";   // 打开所有
        default:                        return "UNKNOWN";  // 未知动作
    }
}

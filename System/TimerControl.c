/**
 ******************************************************************************
 * @file    TimerControl.c
 * @brief   定时器控制模块实现
 ******************************************************************************
 */

#include "TimerControl.h"
#include "SystemMode.h"
#include "LED.h"
#include "Relay.h"
#include "StepperMotor.h"
#include "Delay.h"
#include "OLED.h"

/**
 * @brief  定时器控制模块初始化
 */
void TimerControl_Init(void)
{
    // 预留扩展
}

/**
 * @brief  启动定时器
 */
void TimerControl_Start(void)
{
    // 设置倒计时时间
    g_system.timer.remain_seconds = TIMER_PRESETS[g_system.timer.preset_index];

    // 切换到运行状态
    g_system.timer.status = TIMER_RUNNING;
}

/**
 * @brief  停止定时器
 */
void TimerControl_Stop(void)
{
    // 切换到停止状态
    g_system.timer.status = TIMER_STOPPED;

    // 清零剩余时间
    g_system.timer.remain_seconds = 0;
}

/**
 * @brief  重置定时器（从完成状态返回停止状态）
 */
void TimerControl_Reset(void)
{
    g_system.timer.status = TIMER_STOPPED;
    g_system.timer.remain_seconds = 0;
}

/**
 * @brief  定时器倒计时处理（每秒调用一次）
 */
void TimerControl_Tick(void)
{
    // 只有在运行状态才执行倒计时
    if (g_system.timer.status != TIMER_RUNNING) {
        return;
    }

    // 倒计时递减
    if (g_system.timer.remain_seconds > 0) {
        g_system.timer.remain_seconds--;
    }

    // 时间到达0，执行动作
    if (g_system.timer.remain_seconds == 0) {
        TimerControl_ExecuteAction();
        TimerControl_Alert();
        g_system.timer.status = TIMER_FINISHED;
    }
}

/**
 * @brief  执行定时动作
 */
void TimerControl_ExecuteAction(void)
{
    switch (g_system.timer.action) {
        case TIMER_ACTION_NONE:
            // 仅提醒，不执行动作
            break;

        case TIMER_ACTION_LED_OFF:
            // 关闭LED
            g_system.led_mode = LED_OFF;
            g_system.led_brightness = 0;
            LED_SetMode(LED_OFF, 0);
            break;

        case TIMER_ACTION_FAN_OFF:
            // 关闭风扇
            g_system.fan_status = 0;
            Relay_Fan_Off();
            break;

        case TIMER_ACTION_WINDOW_CLOSE:
            // 关闭窗户
            if (g_system.window_status != WINDOW_CLOSED) {
                g_system.window_status = WINDOW_CLOSING;
                StepperMotor_RotateAngle(90, 3);  // 顺时针关闭
                g_system.window_status = WINDOW_CLOSED;
            }
            break;

        case TIMER_ACTION_ALL_OFF:
            // 关闭所有设备
            g_system.led_mode = LED_OFF;
            g_system.led_brightness = 0;
            LED_SetMode(LED_OFF, 0);
            g_system.fan_status = 0;
            Relay_Fan_Off();
            if (g_system.window_status != WINDOW_CLOSED) {
                g_system.window_status = WINDOW_CLOSING;
                StepperMotor_RotateAngle(90, 3);
                g_system.window_status = WINDOW_CLOSED;
            }
            break;

        case TIMER_ACTION_LED_ON:
            // 打开LED（混合模式，100%亮度）
            g_system.led_mode = LED_MIX;
            g_system.led_brightness = 100;
            LED_SetMode(LED_MIX, 100);
            break;

        case TIMER_ACTION_FAN_ON:
            // 打开风扇
            g_system.fan_status = 1;
            Relay_Fan_On();
            break;

        case TIMER_ACTION_WINDOW_OPEN:
            // 打开窗户
            if (g_system.window_status != WINDOW_OPEN) {
                g_system.window_status = WINDOW_OPENING;
                StepperMotor_RotateAngle(-90, 3);  // 逆时针打开
                g_system.window_status = WINDOW_OPEN;
            }
            break;

        case TIMER_ACTION_ALL_ON:
            // 打开所有设备
            g_system.led_mode = LED_MIX;
            g_system.led_brightness = 100;
            LED_SetMode(LED_MIX, 100);
            g_system.fan_status = 1;
            Relay_Fan_On();
            if (g_system.window_status != WINDOW_OPEN) {
                g_system.window_status = WINDOW_OPENING;
                StepperMotor_RotateAngle(-90, 3);
                g_system.window_status = WINDOW_OPEN;
            }
            break;
    }
}

/**
 * @brief  定时器提醒（OLED整行闪烁3次）
 */
void TimerControl_Alert(void)
{
    // OLED第4行整行闪烁3次提醒
    for (uint8_t i = 0; i < 3; i++) {
        // 显示提醒信息
        OLED_ShowString(4, 1, "!!! TIME UP !!!");
        Delay_ms(500);  // 显示500ms
        // 清空第4行
        OLED_ShowString(4, 1, "                ");
        Delay_ms(500);  // 熄灭500ms
    }
}

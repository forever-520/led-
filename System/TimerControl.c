/**
 ******************************************************************************
 * @file    TimerControl.c
 * @brief   定时器控制模块实现
 * @note    实现智能灯光系统的定时功能，支持多种定时动作
 *          包括定时开关LED、风扇、窗户等设备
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
 * @note   预留扩展接口，当前无需初始化操作
 * @retval 无
 */
void TimerControl_Init(void)
{
    // 预留扩展
}

/**
 * @brief  启动定时器
 * @note   根据当前选择的预设档位设置倒计时时间，并切换到运行状态
 *         定时器启动后，主循环中的Tick函数会每秒递减剩余时间
 * @retval 无
 */
void TimerControl_Start(void)
{
    // 设置倒计时时间（从预设档位数组中获取对应的秒数）
    g_system.timer.remain_seconds = TIMER_PRESETS[g_system.timer.preset_index];

    // 切换到运行状态
    g_system.timer.status = TIMER_RUNNING;
}

/**
 * @brief  停止定时器
 * @note   停止正在运行的定时器，清零剩余时间
 *         可由用户手动停止，也可由系统自动停止
 * @retval 无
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
 * @note   定时器完成后，用户确认后调用此函数重置定时器
 *         可以重新设置时间和动作，准备下次使用
 * @retval 无
 */
void TimerControl_Reset(void)
{
    // 切换到停止状态
    g_system.timer.status = TIMER_STOPPED;

    // 清零剩余时间
    g_system.timer.remain_seconds = 0;
}

/**
 * @brief  定时器倒计时处理（每秒调用一次）
 * @note   在主循环中每秒调用一次，用于倒计时递减
 *         当倒计时到达0时，执行预设动作并切换到完成状态
 * @retval 无
 */
void TimerControl_Tick(void)
{
    // 只有在运行状态才执行倒计时
    if (g_system.timer.status != TIMER_RUNNING) {
        return;  // 非运行状态，直接返回
    }

    // 倒计时递减
    if (g_system.timer.remain_seconds > 0) {
        g_system.timer.remain_seconds--;  // 每次递减1秒
    }

    // 时间到达0，执行预设动作
    if (g_system.timer.remain_seconds == 0) {
        TimerControl_ExecuteAction();  // 执行预设的定时动作
        TimerControl_Alert();          // OLED闪烁提醒用户
        g_system.timer.status = TIMER_FINISHED;  // 切换到完成状态
    }
}

/**
 * @brief  执行定时动作
 * @note   根据用户预设的定时动作类型，执行相应的设备控制操作
 *         支持9种定时动作：仅提醒、LED开关、风扇开关、窗户开关、全部开关
 * @retval 无
 */
void TimerControl_ExecuteAction(void)
{
    switch (g_system.timer.action) {
        case TIMER_ACTION_NONE:
            // 仅提醒，不执行任何设备动作（仅OLED闪烁提醒）
            break;

        case TIMER_ACTION_LED_OFF:
            // 动作1：关闭LED灯
            g_system.led_mode = LED_OFF;          // 设置LED模式为关闭
            g_system.led_brightness = 0;          // 亮度设为0
            LED_SetMode(LED_OFF, 0);              // 更新LED硬件状态
            break;

        case TIMER_ACTION_FAN_OFF:
            // 动作2：关闭风扇
            g_system.fan_status = 0;              // 设置风扇状态为关闭
            Relay_Fan_Off();                      // 通过继电器关闭风扇
            break;

        case TIMER_ACTION_WINDOW_CLOSE:
            // 动作3：关闭窗户
            if (g_system.window_status != WINDOW_CLOSED) {  // 检查窗户是否已关闭
                g_system.window_status = WINDOW_CLOSING;     // 设置为正在关闭状态
                StepperMotor_RotateAngle(90, 3);             // 步进电机顺时针旋转90度关闭窗户
                g_system.window_status = WINDOW_CLOSED;      // 设置为已关闭状态
            }
            break;

        case TIMER_ACTION_ALL_OFF:
            // 动作4：关闭所有设备（LED+风扇+窗户）
            // 关闭LED
            g_system.led_mode = LED_OFF;
            g_system.led_brightness = 0;
            LED_SetMode(LED_OFF, 0);
            // 关闭风扇
            g_system.fan_status = 0;
            Relay_Fan_Off();
            // 关闭窗户
            if (g_system.window_status != WINDOW_CLOSED) {
                g_system.window_status = WINDOW_CLOSING;
                StepperMotor_RotateAngle(90, 3);
                g_system.window_status = WINDOW_CLOSED;
            }
            break;

        case TIMER_ACTION_LED_ON:
            // 动作5：打开LED（混合模式，100%亮度）
            g_system.led_mode = LED_MIX;          // 设置为冷暖混合模式
            g_system.led_brightness = 100;        // 亮度设为最大
            LED_SetMode(LED_MIX, 100);            // 更新LED硬件状态
            break;

        case TIMER_ACTION_FAN_ON:
            // 动作6：打开风扇
            g_system.fan_status = 1;              // 设置风扇状态为打开
            Relay_Fan_On();                       // 通过继电器打开风扇
            break;

        case TIMER_ACTION_WINDOW_OPEN:
            // 动作7：打开窗户
            if (g_system.window_status != WINDOW_OPEN) {    // 检查窗户是否已打开
                g_system.window_status = WINDOW_OPENING;     // 设置为正在打开状态
                StepperMotor_RotateAngle(-90, 3);            // 步进电机逆时针旋转90度打开窗户
                g_system.window_status = WINDOW_OPEN;        // 设置为已打开状态
            }
            break;

        case TIMER_ACTION_ALL_ON:
            // 动作8：打开所有设备（LED+风扇+窗户）
            // 打开LED
            g_system.led_mode = LED_MIX;
            g_system.led_brightness = 100;
            LED_SetMode(LED_MIX, 100);
            // 打开风扇
            g_system.fan_status = 1;
            Relay_Fan_On();
            // 打开窗户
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
 * @note   定时时间到达后，在OLED第4行显示提醒信息并闪烁3次
 *         用于吸引用户注意，提醒定时器已完成
 * @retval 无
 */
void TimerControl_Alert(void)
{
    // OLED第4行整行闪烁3次提醒用户
    for (uint8_t i = 0; i < 3; i++) {
        // 显示提醒信息 "!!! TIME UP !!!"
        OLED_ShowString(4, 1, "!!! TIME UP !!!");
        Delay_ms(500);  // 显示500ms（亮）

        // 清空第4行（用空格填充）
        OLED_ShowString(4, 1, "                ");
        Delay_ms(500);  // 熄灭500ms（暗）
    }
}

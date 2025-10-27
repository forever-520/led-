/**
 ******************************************************************************
 * @file    CloudControl.c
 * @brief   云平台控制模块实现
 * @note    处理云平台（MQTT）下发的控制命令，执行设备控制操作
 *          支持远程控制LED、风扇、窗户、定时器等所有设备
 *          上传系统状态到云平台，实现远程监控
 ******************************************************************************
 */

#include "CloudControl.h"
#include "SystemMode.h"
#include "LED.h"
#include "Relay.h"
#include "StepperMotor.h"
#include "TimerControl.h"

/**
 * @brief  云控制模块初始化
 * @note   预留扩展接口，当前无需初始化操作
 * @retval 无
 */
void CloudControl_Init(void)
{
    // 预留扩展
}

/**
 * @brief  执行云平台下发的控制命令
 * @param  cmd: 云平台命令结构体指针
 * @note   处理云平台下发的各种控制命令，包括：
 *         - 系统模式切换
 *         - LED开关和亮度控制
 *         - 风扇开关控制
 *         - 窗户开关控制
 *         - 定时器设置和控制
 * @retval 无
 */
void CloudControl_ExecuteCommand(CloudCommand_t *cmd)
{
    // 1. 系统模式切换
    // 如果云平台指定了系统模式，则切换到指定模式
    if (cmd->system_mode != 0xFF && cmd->system_mode <= MODE_REMOTE) {
        g_system.system_mode = (SystemMode_t)cmd->system_mode;  // 切换系统模式
        if (cmd->system_mode == MODE_REMOTE) {
            g_system.remote_page = REMOTE_PAGE_MAIN;  // 进入远程模式时，重置为主界面
        }
    }

    // 1.1 自动切换到远程模式（智能判断）
    // 若收到云端"调灯/风扇/窗户"命令，则自动切换到Remote模式
    // 以确保远程控制在任意当前模式下都能生效，且避免与手动/自动逻辑冲突
    if ((cmd->led_ctrl_mode != 0xFF && cmd->led_ctrl_mode <= LED_MIX) ||
        (cmd->led_ctrl_brightness != 0xFF && cmd->led_ctrl_brightness <= 100) ||
        (cmd->motor != 0xFF) ||
        (cmd->window_ctrl != 0xFF)) {
        if (g_system.system_mode != MODE_REMOTE) {
            g_system.system_mode = MODE_REMOTE;        // 自动切换到远程模式
            g_system.remote_page = REMOTE_PAGE_MAIN;   // 重置为主界面
        }
    }

    // 2. LED模式和亮度控制（仅在远程模式下响应，避免与手动/自动冲突）
    if (g_system.system_mode == MODE_REMOTE) {
        // 2.1 同时设置LED模式和亮度
        if (cmd->led_ctrl_mode != 0xFF && cmd->led_ctrl_mode <= LED_MIX) {
            g_system.led_mode = (LEDMode_t)cmd->led_ctrl_mode;  // 设置LED模式（冷/暖/混合/关闭）

            // 如果同时设置了亮度，使用设置值；否则使用默认值
            if (cmd->led_ctrl_brightness != 0xFF && cmd->led_ctrl_brightness <= 100) {
                g_system.led_brightness = cmd->led_ctrl_brightness;  // 使用云平台指定的亮度
            } else if (g_system.led_mode != LED_OFF) {
                g_system.led_brightness = 100;  // 默认亮度100%
            }
            LED_SetMode(g_system.led_mode, g_system.led_brightness);  // 更新LED硬件状态
        }
        // 2.2 仅设置亮度（不改变LED模式）
        else if (cmd->led_ctrl_brightness != 0xFF && cmd->led_ctrl_brightness <= 100) {
            if (g_system.led_mode != LED_OFF) {  // 仅当LED已开启时才调整亮度
                g_system.led_brightness = cmd->led_ctrl_brightness;
                LED_SetMode(g_system.led_mode, g_system.led_brightness);  // 更新LED硬件状态
            }
        }
    }

    // 3. 风扇控制（motor字段）
    // 注意：motor字段用于控制风扇开关（继电器控制）
    if (cmd->motor != 0xFF) {
        if (cmd->motor == 1) {
            // 云平台指令：打开风扇
            if (!g_system.fan_status) {  // 检查风扇是否已开启
                g_system.fan_status = 1;  // 设置风扇状态为开启
                Relay_Fan_On();           // 通过继电器打开风扇
            }
        } else if (cmd->motor == 0) {
            // 云平台指令：关闭风扇
            if (g_system.fan_status) {    // 检查风扇是否已关闭
                g_system.fan_status = 0;  // 设置风扇状态为关闭
                Relay_Fan_Off();          // 通过继电器关闭风扇
            }
        }
    }

    // 4. 窗户控制（window_ctrl字段）
    // 注意：window_ctrl字段用于控制窗户开关（步进电机控制）
    if (cmd->window_ctrl != 0xFF) {
        if (cmd->window_ctrl == 1) {
            // 云平台指令：打开窗户
            if (g_system.window_status == WINDOW_CLOSED) {  // 检查窗户是否已关闭
                g_system.window_status = WINDOW_OPENING;     // 设置为正在打开状态
                StepperMotor_RotateAngle(90, 3);             // 步进电机顺时针旋转90度打开窗户
                g_system.window_status = WINDOW_OPEN;        // 设置为已打开状态
            }
        } else if (cmd->window_ctrl == 0) {
            // 云平台指令：关闭窗户
            if (g_system.window_status == WINDOW_OPEN) {    // 检查窗户是否已打开
                g_system.window_status = WINDOW_CLOSING;     // 设置为正在关闭状态
                StepperMotor_RotateAngle(-90, 3);            // 步进电机逆时针旋转90度关闭窗户
                g_system.window_status = WINDOW_CLOSED;      // 设置为已关闭状态
            }
        }
    }

    // 5. 定时器预设档位设置
    // 云平台可以设置定时器的预设时间档位（0-8档，对应5秒-60分钟）
    if (cmd->timer_preset != 0xFF && cmd->timer_preset < 9) {
        g_system.timer.preset_index = cmd->timer_preset;  // 设置定时器预设档位
    }

    // 6. 定时器动作设置
    // 云平台可以设置定时器完成后的执行动作（9种动作）
    if (cmd->timer_action != 0xFF && cmd->timer_action <= TIMER_ACTION_ALL_OFF) {
        g_system.timer.action = (TimerAction_t)cmd->timer_action;  // 设置定时器动作
    }

    // 7. 定时器控制（启动/停止）
    if (cmd->timer_ctrl != 0xFF) {
        if (cmd->timer_ctrl == 1) {
            // 云平台指令：启动定时器
            TimerControl_Start();  // 启动定时器，开始倒计时
        } else if (cmd->timer_ctrl == 0) {
            // 云平台指令：停止定时器
            TimerControl_Stop();   // 停止定时器，清零剩余时间
        }
    }
}

/**
 * @brief  上传系统状态到云平台
 * @note   周期性调用，将当前系统的所有状态数据上传到云平台
 *         通过ESP8266模块发送MQTT消息到云平台
 *         云平台可以实时监控设备状态和传感器数据
 * @retval 无
 */
void CloudControl_UploadStatus(void)
{
    // 调用ESP8266模块的数据发送函数，上传以下状态：
    ESP8266_SendSystemData(
        g_system.temperature,           // 当前温度（摄氏度）
        g_system.humidity,              // 当前湿度（百分比）
        g_system.light_percent,         // 当前光照强度（百分比）
        g_system.system_mode,           // 系统模式（手动/自动/远程）
        g_system.led_mode,              // LED模式（冷/暖/混合/关闭）
        g_system.led_brightness,        // LED亮度（0-100%）
        g_system.fan_status,            // 风扇状态（0:关闭 1:开启）
        g_system.window_status,         // 窗户状态（关闭/正在打开/打开/正在关闭）
        g_system.timer.status,          // 定时器状态（停止/运行/完成）
        g_system.timer.remain_seconds   // 定时器剩余时间（秒）
    );
}

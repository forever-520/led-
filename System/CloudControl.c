/**
 ******************************************************************************
 * @file    CloudControl.c
 * @brief   云平台控制模块实现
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
 */
void CloudControl_Init(void)
{
    // 预留扩展
}

/**
 * @brief  执行云平台命令
 */
void CloudControl_ExecuteCommand(CloudCommand_t *cmd)
{
    // 1. 系统模式切换
    if (cmd->system_mode != 0xFF && cmd->system_mode <= MODE_REMOTE) {
        g_system.system_mode = (SystemMode_t)cmd->system_mode;
        if (cmd->system_mode == MODE_REMOTE) {
            g_system.remote_page = REMOTE_PAGE_MAIN;
        }
    }

    // 1.1 若收到云端“调灯/风扇/窗户”命令，则自动切换到Remote模式
    // 以确保远程控制在任意当前模式下都能生效，且避免与手动/自动逻辑打架
    if ((cmd->led_ctrl_mode != 0xFF && cmd->led_ctrl_mode <= LED_MIX) ||
        (cmd->led_ctrl_brightness != 0xFF && cmd->led_ctrl_brightness <= 100) ||
        (cmd->motor != 0xFF) ||
        (cmd->window_ctrl != 0xFF)) {
        if (g_system.system_mode != MODE_REMOTE) {
            g_system.system_mode = MODE_REMOTE;
            g_system.remote_page = REMOTE_PAGE_MAIN;
        }
    }

    // 2. LED模式控制（仅在远程模式下响应，避免与手动/自动冲突）
    if (g_system.system_mode == MODE_REMOTE) {
        if (cmd->led_ctrl_mode != 0xFF && cmd->led_ctrl_mode <= LED_MIX) {
            g_system.led_mode = (LEDMode_t)cmd->led_ctrl_mode;
            // 如果同时设置了亮度，使用设置值；否则使用默认值
            if (cmd->led_ctrl_brightness != 0xFF && cmd->led_ctrl_brightness <= 100) {
                g_system.led_brightness = cmd->led_ctrl_brightness;
            } else if (g_system.led_mode != LED_OFF) {
                g_system.led_brightness = 100;
            }
            LED_SetMode(g_system.led_mode, g_system.led_brightness);
        }
        // 仅设置亮度（不改变模式）
        else if (cmd->led_ctrl_brightness != 0xFF && cmd->led_ctrl_brightness <= 100) {
            if (g_system.led_mode != LED_OFF) {
                g_system.led_brightness = cmd->led_ctrl_brightness;
                LED_SetMode(g_system.led_mode, g_system.led_brightness);
            }
        }
    }

    // 3. 风扇控制（motor 字段）
    // 说明：之前误将 motor 用于窗户，现按协议改为风扇开关
    if (cmd->motor != 0xFF) {
        if (cmd->motor == 1) {
            if (!g_system.fan_status) {
                g_system.fan_status = 1;
                Relay_Fan_On();
            }
        } else if (cmd->motor == 0) {
            if (g_system.fan_status) {
                g_system.fan_status = 0;
                Relay_Fan_Off();
            }
        }
    }

    // 4. 窗户直接控制（与motor功能相同，提供两种控制方式）
    if (cmd->window_ctrl != 0xFF) {
        if (cmd->window_ctrl == 1) {
            if (g_system.window_status == WINDOW_CLOSED) {
                g_system.window_status = WINDOW_OPENING;
                StepperMotor_RotateAngle(90, 3);
                g_system.window_status = WINDOW_OPEN;
            }
        } else if (cmd->window_ctrl == 0) {
            if (g_system.window_status == WINDOW_OPEN) {
                g_system.window_status = WINDOW_CLOSING;
                StepperMotor_RotateAngle(-90, 3);
                g_system.window_status = WINDOW_CLOSED;
            }
        }
    }

    // 5. 定时器预设档位
    if (cmd->timer_preset != 0xFF && cmd->timer_preset < 9) {
        g_system.timer.preset_index = cmd->timer_preset;
    }

    // 6. 定时器动作
    if (cmd->timer_action != 0xFF && cmd->timer_action <= TIMER_ACTION_ALL_OFF) {
        g_system.timer.action = (TimerAction_t)cmd->timer_action;
    }

    // 7. 定时器控制
    if (cmd->timer_ctrl != 0xFF) {
        if (cmd->timer_ctrl == 1) {
            // 启动定时器
            TimerControl_Start();
        } else if (cmd->timer_ctrl == 0) {
            // 停止定时器
            TimerControl_Stop();
        }
    }
}

/**
 * @brief  发送系统状态到云平台
 */
void CloudControl_UploadStatus(void)
{
    ESP8266_SendSystemData(
        g_system.temperature,
        g_system.humidity,
        g_system.light_percent,
        g_system.system_mode,
        g_system.led_mode,
        g_system.led_brightness,
        g_system.fan_status,
        g_system.window_status,
        g_system.timer.status,
        g_system.timer.remain_seconds
    );
}

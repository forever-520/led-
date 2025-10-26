/**
 ******************************************************************************
 * @file    VoiceControl.c
 * @brief   语音控制模块实现
 * @note    将语音命令映射到系统控制函数
 ******************************************************************************
 */

#include "VoiceControl.h"
#include "SU03T.h"
#include "SystemMode.h"
#include "LED.h"
#include "Relay.h"
#include "StepperMotor.h"
#include "Serial.h"

// ============================================================================
// 函数实现
// ============================================================================

/**
 * @brief  语音控制模块初始化
 */
void VoiceControl_Init(void)
{
    // SU03T底层初始化
    SU03T_Init();

    Serial_Printf("[VoiceControl] Voice control initialized\r\n");
}

/**
 * @brief  处理语音命令
 * @note   在主循环中调用，检查并执行语音命令
 */
void VoiceControl_Process(void)
{
    // 检查是否有新的语音命令
    while (SU03T_HasCommand())
    {
        uint8_t cmd = SU03T_GetCommand();
        if (cmd != 0)
        {
            Serial_Printf("[VoiceControl] Received command: 0x%02X\r\n", cmd);
            VoiceControl_ExecuteCommand(cmd);
        }
    }
}

/**
 * @brief  执行单个语音命令
 * @param  cmd: 语音命令代码（0x11-0x1B）
 */
void VoiceControl_ExecuteCommand(uint8_t cmd)
{
    switch (cmd)
    {
        // ==================== LED控制 ====================
        case VOICE_CMD_LED_ON:  // 0x11 打开台灯
            Serial_Printf("[Voice] Turn ON LED\r\n");
            // 打开LED，使用混合模式，亮度100%
            g_system.led_mode = LED_MIX;
            g_system.led_brightness = 100;
            LED_SetMode(LED_MIX, 100);
            break;

        case VOICE_CMD_LED_OFF:  // 0x12 关闭台灯
            Serial_Printf("[Voice] Turn OFF LED\r\n");
            g_system.led_mode = LED_OFF;
            LED_SetMode(LED_OFF, 0);
            break;

        case VOICE_CMD_BRIGHTNESS_UP:  // 0x13 调亮一点（+20%）
            Serial_Printf("[Voice] Brightness UP\r\n");
            // 如果LED是关闭状态，先打开（混合模式50%）
            if (g_system.led_mode == LED_OFF)
            {
                g_system.led_mode = LED_MIX;
                g_system.led_brightness = 50;
                LED_SetMode(LED_MIX, 50);
            }
            else
            {
                // 在当前亮度基础上+20%
                if (g_system.led_brightness <= 80)
                {
                    g_system.led_brightness += 20;
                }
                else
                {
                    g_system.led_brightness = 100;  // 最大100%
                }
                LED_SetBrightness(g_system.led_brightness);
            }
            Serial_Printf("[Voice] Brightness: %d%%\r\n", g_system.led_brightness);
            break;

        case VOICE_CMD_BRIGHTNESS_DOWN:  // 0x14 调暗一点（-20%）
            Serial_Printf("[Voice] Brightness DOWN\r\n");
            // 如果LED已关闭，不做处理
            if (g_system.led_mode != LED_OFF)
            {
                // 在当前亮度基础上-20%
                if (g_system.led_brightness >= 20)
                {
                    g_system.led_brightness -= 20;
                    LED_SetBrightness(g_system.led_brightness);
                }
                else
                {
                    g_system.led_brightness = 0;
                    g_system.led_mode = LED_OFF;  // 亮度为0时关闭
                    LED_SetMode(LED_OFF, 0);
                }
                Serial_Printf("[Voice] Brightness: %d%%\r\n", g_system.led_brightness);
            }
            break;

        // ==================== 风扇控制 ====================
        case VOICE_CMD_FAN_ON:  // 0x15 打开风扇
            Serial_Printf("[Voice] Turn ON Fan\r\n");
            g_system.fan_status = 1;
            Relay_Fan_On();
            break;

        case VOICE_CMD_FAN_OFF:  // 0x16 关闭风扇
            Serial_Printf("[Voice] Turn OFF Fan\r\n");
            g_system.fan_status = 0;
            Relay_Fan_Off();
            break;

        // ==================== 窗户控制 ====================
        case VOICE_CMD_WINDOW_OPEN:  // 0x17 打开窗户
            Serial_Printf("[Voice] Open Window\r\n");
            if (g_system.window_status == WINDOW_CLOSED)
            {
                g_system.window_status = WINDOW_OPENING;
                StepperMotor_RotateAngle(90, 3);  // 顺时针旋转90度
                g_system.window_status = WINDOW_OPEN;
            }
            break;

        case VOICE_CMD_WINDOW_CLOSE:  // 0x18 关闭窗户
            Serial_Printf("[Voice] Close Window\r\n");
            if (g_system.window_status == WINDOW_OPEN)
            {
                g_system.window_status = WINDOW_CLOSING;
                StepperMotor_RotateAngle(-90, 3);  // 逆时针旋转90度
                g_system.window_status = WINDOW_CLOSED;
            }
            break;

        // ==================== 模式切换 ====================
        case VOICE_CMD_MODE_STUDY:  // 0x19 学习模式（冷光）
            Serial_Printf("[Voice] Study Mode (Cold Light)\r\n");
            g_system.led_mode = LED_COLD;
            g_system.led_brightness = 100;  // 学习模式亮度100%
            LED_SetMode(LED_COLD, 100);
            break;

        case VOICE_CMD_MODE_EYECARE:  // 0x20 护眼模式（暖光）
            Serial_Printf("[Voice] Eye-care Mode (Warm Light)\r\n");
            g_system.led_mode = LED_WARM;
            g_system.led_brightness = 80;  // 护眼模式亮度80%
            LED_SetMode(LED_WARM, 80);
            break;

        case VOICE_CMD_MODE_LEISURE:  // 0x22 休闲模式（混合光）
            Serial_Printf("[Voice] Leisure Mode (Mix Light)\r\n");
            g_system.led_mode = LED_MIX;
            g_system.led_brightness = 60;  // 休闲模式亮度60%
            LED_SetMode(LED_MIX, 60);
            break;

        default:
            Serial_Printf("[Voice] Unknown command: 0x%02X\r\n", cmd);
            break;
    }
}

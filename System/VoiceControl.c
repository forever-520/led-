/**
 ******************************************************************************
 * @file    VoiceControl.c
 * @brief   语音控制模块实现
 * @note    将SU03T语音识别模块接收到的语音命令映射到系统控制函数
 *          支持LED开关、亮度调节、风扇控制、窗户控制、模式切换等功能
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
 * @note   初始化SU03T语音识别模块硬件
 *         配置串口通信，准备接收语音命令
 * @retval 无
 */
void VoiceControl_Init(void)
{
    // SU03T底层初始化（配置串口、复位模块等）
    SU03T_Init();

    // 串口输出初始化成功信息（用于调试）
    Serial_Printf("[VoiceControl] Voice control initialized\r\n");
}

/**
 * @brief  处理语音命令（主循环中周期调用）
 * @note   检查SU03T模块是否接收到新的语音命令
 *         如果有新命令，则调用执行函数处理
 * @retval 无
 */
void VoiceControl_Process(void)
{
    // 循环检查是否有新的语音命令
    while (SU03T_HasCommand())
    {
        uint8_t cmd = SU03T_GetCommand();  // 从命令队列获取一条命令
        if (cmd != 0)
        {
            // 串口输出接收到的命令代码（用于调试）
            Serial_Printf("[VoiceControl] Received command: 0x%02X\r\n", cmd);

            // 执行语音命令
            VoiceControl_ExecuteCommand(cmd);
        }
    }
}

/**
 * @brief  执行单个语音命令
 * @param  cmd: 语音命令代码（0x11-0x22）
 * @note   根据命令代码执行相应的设备控制操作
 *         支持12种语音命令：LED开关、亮度调节、风扇开关、窗户开关、模式切换
 * @retval 无
 */
void VoiceControl_ExecuteCommand(uint8_t cmd)
{
    switch (cmd)
    {
        // ==================== LED控制 ====================
        case VOICE_CMD_LED_ON:  // 0x11 语音命令：打开台灯
            Serial_Printf("[Voice] Turn ON LED\r\n");
            // 打开LED，使用冷暖混合模式，亮度100%
            g_system.led_mode = LED_MIX;        // 设置为冷暖混合模式
            g_system.led_brightness = 100;      // 亮度设为最大
            LED_SetMode(LED_MIX, 100);          // 更新LED硬件状态
            break;

        case VOICE_CMD_LED_OFF:  // 0x12 语音命令：关闭台灯
            Serial_Printf("[Voice] Turn OFF LED\r\n");
            g_system.led_mode = LED_OFF;        // 设置LED模式为关闭
            LED_SetMode(LED_OFF, 0);            // 更新LED硬件状态
            break;

        case VOICE_CMD_BRIGHTNESS_UP:  // 0x13 语音命令：调亮一点（+20%）
            Serial_Printf("[Voice] Brightness UP\r\n");
            // 如果LED是关闭状态，先打开（混合模式50%）
            if (g_system.led_mode == LED_OFF)
            {
                g_system.led_mode = LED_MIX;      // 设置为冷暖混合模式
                g_system.led_brightness = 50;     // 初始亮度50%
                LED_SetMode(LED_MIX, 50);         // 更新LED硬件状态
            }
            else
            {
                // LED已开启，在当前亮度基础上增加20%
                if (g_system.led_brightness <= 80)
                {
                    g_system.led_brightness += 20;  // 增加20%
                }
                else
                {
                    g_system.led_brightness = 100;  // 最大亮度限制为100%
                }
                LED_SetBrightness(g_system.led_brightness);  // 更新亮度
            }
            // 输出当前亮度（用于调试）
            Serial_Printf("[Voice] Brightness: %d%%\r\n", g_system.led_brightness);
            break;

        case VOICE_CMD_BRIGHTNESS_DOWN:  // 0x14 语音命令：调暗一点（-20%）
            Serial_Printf("[Voice] Brightness DOWN\r\n");
            // 如果LED已关闭，不做任何处理
            if (g_system.led_mode != LED_OFF)
            {
                // LED已开启，在当前亮度基础上减少20%
                if (g_system.led_brightness >= 20)
                {
                    g_system.led_brightness -= 20;  // 减少20%
                    LED_SetBrightness(g_system.led_brightness);  // 更新亮度
                }
                else
                {
                    // 亮度低于20%时，直接关闭LED
                    g_system.led_brightness = 0;
                    g_system.led_mode = LED_OFF;
                    LED_SetMode(LED_OFF, 0);
                }
                // 输出当前亮度（用于调试）
                Serial_Printf("[Voice] Brightness: %d%%\r\n", g_system.led_brightness);
            }
            break;

        // ==================== 风扇控制 ====================
        case VOICE_CMD_FAN_ON:  // 0x15 语音命令：打开风扇
            Serial_Printf("[Voice] Turn ON Fan\r\n");
            g_system.fan_status = 1;  // 设置风扇状态为开启
            Relay_Fan_On();           // 通过继电器打开风扇
            break;

        case VOICE_CMD_FAN_OFF:  // 0x16 语音命令：关闭风扇
            Serial_Printf("[Voice] Turn OFF Fan\r\n");
            g_system.fan_status = 0;  // 设置风扇状态为关闭
            Relay_Fan_Off();          // 通过继电器关闭风扇
            break;

        // ==================== 窗户控制 ====================
        case VOICE_CMD_WINDOW_OPEN:  // 0x17 语音命令：打开窗户
            Serial_Printf("[Voice] Open Window\r\n");
            if (g_system.window_status == WINDOW_CLOSED)  // 检查窗户是否已关闭
            {
                g_system.window_status = WINDOW_OPENING;   // 设置为正在打开状态
                StepperMotor_RotateAngle(90, 3);           // 步进电机顺时针旋转90度打开窗户
                g_system.window_status = WINDOW_OPEN;      // 设置为已打开状态
            }
            break;

        case VOICE_CMD_WINDOW_CLOSE:  // 0x18 语音命令：关闭窗户
            Serial_Printf("[Voice] Close Window\r\n");
            if (g_system.window_status == WINDOW_OPEN)    // 检查窗户是否已打开
            {
                g_system.window_status = WINDOW_CLOSING;   // 设置为正在关闭状态
                StepperMotor_RotateAngle(-90, 3);          // 步进电机逆时针旋转90度关闭窗户
                g_system.window_status = WINDOW_CLOSED;    // 设置为已关闭状态
            }
            break;

        // ==================== 模式切换 ====================
        case VOICE_CMD_MODE_STUDY:  // 0x19 语音命令：学习模式（冷光）
            Serial_Printf("[Voice] Study Mode (Cold Light)\r\n");
            g_system.led_mode = LED_COLD;       // 设置为冷光模式（白光，色温高）
            g_system.led_brightness = 100;      // 学习模式亮度100%（最亮）
            LED_SetMode(LED_COLD, 100);         // 更新LED硬件状态
            break;

        case VOICE_CMD_MODE_EYECARE:  // 0x20 语音命令：护眼模式（暖光）
            Serial_Printf("[Voice] Eye-care Mode (Warm Light)\r\n");
            g_system.led_mode = LED_WARM;       // 设置为暖光模式（黄光，色温低，护眼）
            g_system.led_brightness = 80;       // 护眼模式亮度80%（较柔和）
            LED_SetMode(LED_WARM, 80);          // 更新LED硬件状态
            break;

        case VOICE_CMD_MODE_LEISURE:  // 0x22 语音命令：休闲模式（混合光）
            Serial_Printf("[Voice] Leisure Mode (Mix Light)\r\n");
            g_system.led_mode = LED_MIX;        // 设置为冷暖混合模式（中性光）
            g_system.led_brightness = 60;       // 休闲模式亮度60%（适中）
            LED_SetMode(LED_MIX, 60);           // 更新LED硬件状态
            break;

        default:
            // 未识别的命令代码
            Serial_Printf("[Voice] Unknown command: 0x%02X\r\n", cmd);
            break;
    }
}

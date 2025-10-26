/**
 ******************************************************************************
 * @file    SU03T.h
 * @brief   SU03T语音识别模块驱动头文件
 * @note    通过串口2(USART2)与STM32通信
 *          语音命令通过单字节0x11-0x22表示
 ******************************************************************************
 */

#ifndef __SU03T_H
#define __SU03T_H

#include <stdint.h>

// ============================================================================
// 语音命令代码定义（对应SU03T识别词条）
// ============================================================================

#define VOICE_CMD_LED_ON           0x11   // 打开台灯|请开灯|开灯|打开
#define VOICE_CMD_LED_OFF          0x12   // 关闭台灯|请关灯|关灯
#define VOICE_CMD_BRIGHTNESS_UP    0x13   // 调亮一点|亮一点
#define VOICE_CMD_BRIGHTNESS_DOWN  0x14   // 调暗一点|暗一点
#define VOICE_CMD_FAN_ON           0x15   // 打开风扇|开风扇
#define VOICE_CMD_FAN_OFF          0x16   // 关闭风扇|关风扇
#define VOICE_CMD_WINDOW_OPEN      0x17   // 打开窗户|开窗户
#define VOICE_CMD_WINDOW_CLOSE     0x18   // 关闭窗户|关窗户
#define VOICE_CMD_MODE_STUDY       0x19   // 学习模式（冷光）
#define VOICE_CMD_MODE_EYECARE     0x20   // 护眼模式（暖光）
#define VOICE_CMD_MODE_LEISURE     0x22   // 休闲模式（混合光）

// 接收缓冲区大小
#define SU03T_RX_BUFFER_SIZE       16

// ============================================================================
// 函数声明
// ============================================================================

/**
 * @brief  SU03T模块初始化
 * @note   实际串口硬件初始化由Serial2_Init()完成
 *         此函数仅初始化接收缓冲区
 */
void SU03T_Init(void);

/**
 * @brief  检查是否有新的语音命令
 * @return 1=有新命令，0=无新命令
 */
uint8_t SU03T_HasCommand(void);

/**
 * @brief  获取语音命令数据
 * @return 语音命令字节（0x11-0x19, 0x20, 0x22），无数据时返回0
 */
uint8_t SU03T_GetCommand(void);

/**
 * @brief  串口2接收中断回调函数
 * @param  data: 接收到的字节
 * @note   由USART2_IRQHandler调用
 */
void SU03T_RxCallback(uint8_t data);

#endif /* __SU03T_H */

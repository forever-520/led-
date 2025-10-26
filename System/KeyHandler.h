/**
 ******************************************************************************
 * @file    KeyHandler.h
 * @brief   按键处理模块头文件（处理不同模式下的按键功能）
 ******************************************************************************
 */

#ifndef __KEYHANDLER_H
#define __KEYHANDLER_H

#include "SystemMode.h"
#include "Key.h"  // 引入KeyEvent_t定义

/**
 * @brief  按键处理初始化
 */
void KeyHandler_Init(void);

/**
 * @brief  处理按键事件（根据当前模式调用不同的处理函数）
 * @param  key_num: 按键编号（1-4）
 * @note   旧接口，兼容性保留
 */
void KeyHandler_Process(uint8_t key_num);

/**
 * @brief  处理按键事件（新接口，直接传入KeyEvent_t）
 * @param  event: 按键事件（包含按键编号和类型）
 */
void KeyHandler_ProcessEvent(KeyEvent_t event);

/**
 * @brief  手动模式按键处理（新版，支持长按）
 */
void KeyHandler_Manual_New(KeyEvent_t event);

/**
 * @brief  手动模式按键处理（旧版，兼容）
 */
void KeyHandler_Manual(uint8_t key_num);

/**
 * @brief  自动模式按键处理
 */
void KeyHandler_Auto(uint8_t key_num);

/**
 * @brief  远程模式按键处理（包含主界面和定时界面）
 */
void KeyHandler_Remote(uint8_t key_num);

/**
 * @brief  远程模式按键处理（新版，支持长按）
 */
void KeyHandler_Remote_New(KeyEvent_t event);


#endif /* __KEYHANDLER_H */

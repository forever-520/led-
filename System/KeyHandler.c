/**
 ******************************************************************************
 * @file    KeyHandler.c
 * @brief   按键处理模块实现
 * @note    根据系统当前模式处理按键事件
 *          支持短按和长按识别，不同模式下按键功能不同
 *          手动模式：所有按键可用，支持LED、风扇、窗户控制
 *          自动模式：仅K1可用，用于切换模式
 *          远程模式：支持主界面和定时界面的按键操作
 ******************************************************************************
 */

#include "KeyHandler.h"
#include "SystemMode.h"
#include "TimerControl.h"
#include "Key.h"

/**
 * @brief  按键处理初始化
 * @note   按键硬件已在Key_Init()中初始化，这里预留扩展接口
 * @retval 无
 */
void KeyHandler_Init(void)
{
    // 按键硬件已在Key_Init()中初始化，这里预留扩展
}

/**
 * @brief  处理按键事件（根据当前模式调用不同的处理函数）
 * @param  key_num: 按键编号（1-4）
 * @note   旧接口，兼容性保留，建议使用KeyHandler_ProcessEvent()
 * @retval 无
 */
void KeyHandler_Process(uint8_t key_num)
{
    if (key_num == 0) return;  // 无按键按下，直接返回

    // 获取带长按判断的按键事件
    KeyEvent_t event = Key_Scan();
    if (event.key_num == KEY_NONE) return;  // 无有效按键事件

    // 调用新接口处理按键事件
    KeyHandler_ProcessEvent(event);
}

/**
 * @brief  处理按键事件（新接口，直接传入KeyEvent_t）
 * @param  event: 按键事件（包含按键编号和类型）
 * @note   根据当前系统模式分发按键事件到不同的处理函数
 *         手动模式：KeyHandler_Manual_New()
 *         自动模式：KeyHandler_Auto()
 *         远程模式：KeyHandler_Remote_New()
 * @retval 无
 */
void KeyHandler_ProcessEvent(KeyEvent_t event)
{
    if (event.key_num == KEY_NONE) return;  // 无有效按键事件

    // 根据系统模式分发按键事件
    switch (g_system.system_mode) {
        case MODE_MANUAL:
            KeyHandler_Manual_New(event);  // 手动模式按键处理
            break;
        case MODE_AUTO:
            KeyHandler_Auto(event.key_num);  // 自动模式按键处理（仅K1有效）
            break;
        case MODE_REMOTE:
            KeyHandler_Remote_New(event);  // 远程模式按键处理
            break;
    }
}

/**
 * @brief  手动模式按键处理（新版本，支持长按）
 * @note   K1 点按: 模式切换
 *         K2 长按: LED模式切换（冷→暖→冷暖→关闭）
 *         K2 点按: 亮度增加（+10%）
 *         K3 点按: 亮度减少（-10%）
 *         K4 点按: 风扇开/关
 *         K4 长按: 窗户开/关
 */
void KeyHandler_Manual_New(KeyEvent_t event)
{
    if (event.key_num == KEY_K1) {
        // K1：模式切换（仅短按有效）
        if (event.key_type == KEY_TYPE_SHORT) {
            SystemMode_SwitchNext();
        }
    }
    else if (event.key_num == KEY_K2) {
        if (event.key_type == KEY_TYPE_LONG) {
            // K2 长按：切换LED模式
            SystemMode_SwitchLED();
        } else {
            // K2 点按：亮度增加
            SystemMode_IncreaseBrightness();
        }
    }
    else if (event.key_num == KEY_K3) {
        // K3 点按：亮度减少
        if (event.key_type == KEY_TYPE_SHORT) {
            SystemMode_DecreaseBrightness();
        }
    }
    else if (event.key_num == KEY_K4) {
        if (event.key_type == KEY_TYPE_LONG) {
            // K4 长按：窗户开/关
            SystemMode_ToggleWindow();
        } else {
            // K4 点按：风扇开/关
            SystemMode_ToggleFan();
        }
    }
}

/**
 * @brief  自动模式按键处理
 * @note   自动模式：只有K1有效
 *         K1: 模式切换（退出自动模式）
 *         其他按键：无效（自动控制中）
 */
void KeyHandler_Auto(uint8_t key_num)
{
    if (key_num == KEY_K1) {
        SystemMode_SwitchNext();
    }
    // 其他按键在自动模式下无效
}

/**
 * @brief  远程模式按键处理（包含主界面和定时界面）
 * @note   远程主界面：
 *         K1: 模式切换
 *         K3: 进入定时界面
 *         K2/K4: 无效
 *
 *         定时设置界面（TIMER_STOPPED）：
 *         K1: 启动定时器
 *         K2: 切换时间档位
 *         K3: 返回主界面
 *         K4: 切换定时动作
 *
 *         定时运行界面（TIMER_RUNNING）：
 *         K1: 停止定时器
 *         K3: 返回主界面（定时器后台继续运行）
 *         K2/K4: 无效
 *
 *         定时完成界面（TIMER_FINISHED）：
 *         K1: 确认（返回定时设置界面）
 *         K3: 返回主界面
 *         K2/K4: 无效
 */
void KeyHandler_Remote(uint8_t key_num)
{
    // 判断当前在哪个页面
    if (g_system.remote_page == REMOTE_PAGE_MAIN) {
        // 远程主界面
        switch (key_num) {
            case KEY_K1:
                SystemMode_SwitchNext();
                break;

            case KEY_K3:
                // 进入定时界面
                g_system.remote_page = REMOTE_PAGE_TIMER;
                break;

            // K2和K4在远程主界面无效
        }
    } else if (g_system.remote_page == REMOTE_PAGE_TIMER) {
        // 定时界面
        switch (g_system.timer.status) {
            case TIMER_STOPPED:
                // 定时设置界面
                switch (key_num) {
                    case KEY_K1:
                        // 启动定时器
                        TimerControl_Start();
                        break;

                    case KEY_K2:
                        // 切换时间档位（0-8循环）
                        g_system.timer.preset_index++;
                        if (g_system.timer.preset_index >= 9) {
                            g_system.timer.preset_index = 0;
                        }
                        break;

                    case KEY_K3:
                        // 返回主界面
                        g_system.remote_page = REMOTE_PAGE_MAIN;
                        break;

                    case KEY_K4:
                        // 切换定时动作
                        g_system.timer.action++;
                        if (g_system.timer.action > TIMER_ACTION_ALL_OFF) {
                            g_system.timer.action = TIMER_ACTION_NONE;
                        }
                        break;
                }
                break;

            case TIMER_RUNNING:
                // 定时运行界面
                switch (key_num) {
                    case KEY_K1:
                        // 停止定时器
                        TimerControl_Stop();
                        break;

                    case KEY_K3:
                        // 返回主界面（定时器后台继续运行）
                        g_system.remote_page = REMOTE_PAGE_MAIN;
                        break;

                    // K2和K4在运行时无效
                }
                break;

            case TIMER_FINISHED:
                // 定时完成界面
                switch (key_num) {
                    case KEY_K1:
                        // 确认，重置为停止状态
                        TimerControl_Reset();
                        break;

                    case KEY_K3:
                        // 返回主界面
                        g_system.remote_page = REMOTE_PAGE_MAIN;
                        TimerControl_Reset();
                        break;

                    // K2和K4在完成时无效
                }
                break;
        }
    }
}

/**
 * @brief  远程模式按键处理（新版本，支持长按）
 * @param  event: 按键事件
 * @note   远程主界面：
 *         K1: 模式切换
 *         K3: 进入定时界面
 *
 *         定时设置界面（TIMER_STOPPED）：
 *         K1: 启动定时器
 *         K2 短按: 增加时间档位
 *         K2 长按: 减少时间档位
 *         K3: 返回主界面
 *         K4: 切换定时动作（9种动作循环）
 *
 *         定时运行界面（TIMER_RUNNING）：
 *         K1: 停止定时器
 *         K3: 返回主界面
 *
 *         定时完成界面（TIMER_FINISHED）：
 *         K1: 确认（返回定时设置界面）
 *         K3: 返回主界面
 */
void KeyHandler_Remote_New(KeyEvent_t event)
{
    // 判断当前在哪个页面
    if (g_system.remote_page == REMOTE_PAGE_MAIN) {
        // 远程主界面
        if (event.key_num == KEY_K1 && event.key_type == KEY_TYPE_SHORT) {
            SystemMode_SwitchNext();
        } else if (event.key_num == KEY_K3 && event.key_type == KEY_TYPE_SHORT) {
            // 进入定时界面
            g_system.remote_page = REMOTE_PAGE_TIMER;
        }
    } else if (g_system.remote_page == REMOTE_PAGE_TIMER) {
        // 定时界面
        if (g_system.timer.status == TIMER_STOPPED) {
            // 定时设置界面
            if (event.key_num == KEY_K1 && event.key_type == KEY_TYPE_SHORT) {
                // 启动定时器
                TimerControl_Start();
            } else if (event.key_num == KEY_K2) {
                if (event.key_type == KEY_TYPE_SHORT) {
                    // K2 短按：增加时间档位（0-8循环）
                    g_system.timer.preset_index++;
                    if (g_system.timer.preset_index >= 9) {
                        g_system.timer.preset_index = 0;
                    }
                } else if (event.key_type == KEY_TYPE_LONG) {
                    // K2 长按：减少时间档位（8-0循环）
                    if (g_system.timer.preset_index == 0) {
                        g_system.timer.preset_index = 8;
                    } else {
                        g_system.timer.preset_index--;
                    }
                }
            } else if (event.key_num == KEY_K3 && event.key_type == KEY_TYPE_SHORT) {
                // 返回主界面
                g_system.remote_page = REMOTE_PAGE_MAIN;
            } else if (event.key_num == KEY_K4 && event.key_type == KEY_TYPE_SHORT) {
                // K4：切换定时动作（9种动作循环）
                g_system.timer.action++;
                if (g_system.timer.action > TIMER_ACTION_ALL_ON) {
                    g_system.timer.action = TIMER_ACTION_NONE;
                }
            }
        } else if (g_system.timer.status == TIMER_RUNNING) {
            // 定时运行界面
            if (event.key_num == KEY_K1 && event.key_type == KEY_TYPE_SHORT) {
                // 停止定时器
                TimerControl_Stop();
            } else if (event.key_num == KEY_K3 && event.key_type == KEY_TYPE_SHORT) {
                // 返回主界面（定时器后台继续运行）
                g_system.remote_page = REMOTE_PAGE_MAIN;
            }
        } else if (g_system.timer.status == TIMER_FINISHED) {
            // 定时完成界面
            if (event.key_num == KEY_K1 && event.key_type == KEY_TYPE_SHORT) {
                // 确认，重置为停止状态
                TimerControl_Reset();
            } else if (event.key_num == KEY_K3 && event.key_type == KEY_TYPE_SHORT) {
                // 返回主界面
                g_system.remote_page = REMOTE_PAGE_MAIN;
                TimerControl_Reset();
            }
        }
    }
}

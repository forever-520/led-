#ifndef __KEY_H
#define __KEY_H

#include <stdint.h>

// 按键编号定义
#define KEY_NONE  0   // 无按键按下
#define KEY_K1    1   // 按键1（PB1）：模式切换
#define KEY_K2    2   // 按键2（PB11）：LED模式切换/亮度增加
#define KEY_K3    3   // 按键3（PA4）：亮度减少
#define KEY_K4    4   // 按键4（PA7）：风扇/窗户控制

// 按键类型定义（点按/长按）
#define KEY_TYPE_SHORT  0   // 点按（短按）
#define KEY_TYPE_LONG   1   // 长按

// 按键状态结构体
typedef struct {
    uint8_t key_num;       // 按键编号（KEY_K1-KEY_K4）
    uint8_t key_type;      // 按键类型（点按/长按）
} KeyEvent_t;

void Key_Init(void);
uint8_t Key_GetNum(void);  // 兼容旧接口，返回按键编号
KeyEvent_t Key_Scan(void); // 新接口，返回按键事件（包含长按判断）

#endif

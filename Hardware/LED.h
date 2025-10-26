#ifndef __LED_H
#define __LED_H

#include "stm32f10x.h"

// LED模式枚举
typedef enum {
    LED_OFF = 0,        // 关闭：两个LED都是0%
    LED_COLD,           // 纯冷光：LED1=亮度%, LED2=0%
    LED_WARM,           // 纯暖光：LED1=0%, LED2=亮度%
    LED_MIX             // 混合光：LED1=亮度%, LED2=亮度%
} LEDMode_t;

// 基本开关控制函数（已弃用，建议使用PWM函数）
void LED_Init(void);
void LED1_ON(void);
void LED1_OFF(void);
void LED1_Turn(void);
void LED2_ON(void);
void LED2_OFF(void);
void LED2_Turn(void);

// PWM调光功能函数（推荐使用）
void LED_PWM_Init(void);                                    // 初始化双PWM通道
void LED_SetMode(LEDMode_t mode, uint8_t brightness);       // 设置LED模式和亮度
void LED_SetBrightness(uint8_t brightness);                 // 设置亮度（不改变模式）
LEDMode_t LED_GetMode(void);                                // 获取当前LED模式
uint8_t LED_GetBrightness(void);                            // 获取当前亮度

#endif

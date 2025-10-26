#ifndef __RELAY_H
#define __RELAY_H

#include <stdint.h>

// 继电器编号定义
typedef enum {
    RELAY_1 = 0,    // 继电器1 - 可用于水泵控制
    RELAY_2 = 1,    // 继电器2 - 可用于补光灯控制
    RELAY_3 = 2,    // 继电器3 - 可用于风扇控制
    RELAY_4 = 3,    // 继电器4 - 可用于加热器控制
    RELAY_MAX = 4   // 继电器总数
} Relay_t;

// 继电器状态定义
typedef enum {
    RELAY_OFF = 0,  // 继电器关闭（断开）
    RELAY_ON  = 1   // 继电器开启（吸合）
} RelayState_t;

// 初始化函数
void Relay_Init(void);

// 单个继电器控制
void Relay_On(Relay_t relay);
void Relay_Off(Relay_t relay);
void Relay_Toggle(Relay_t relay);
void Relay_Set(Relay_t relay, RelayState_t state);

// 状态查询
RelayState_t Relay_GetState(Relay_t relay);

// 批量控制（使用位掩码）
void Relay_SetAll(uint8_t mask);
uint8_t Relay_GetAll(void);

// 应用场景函数（可根据农场需求扩展）
void Relay_WaterPump_On(void);      // 开启水泵
void Relay_WaterPump_Off(void);     // 关闭水泵
void Relay_Light_On(void);          // 开启补光灯
void Relay_Light_Off(void);         // 关闭补光灯
void Relay_Fan_On(void);            // 开启风扇
void Relay_Fan_Off(void);           // 关闭风扇
void Relay_Heater_On(void);         // 开启加热器
void Relay_Heater_Off(void);        // 关闭加热器

// 全部控制
void Relay_AllOn(void);             // 开启所有继电器
void Relay_AllOff(void);            // 关闭所有继电器

#endif

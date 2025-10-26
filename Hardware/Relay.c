/**
 ******************************************************************************
 * @file    Relay.c
 * @brief   智能灯光系统继电器控制模块驱动
 * @note    仅使用1路继电器控制风扇（5V继电器）
 *
 *          硬件连接：
 *          继电器3 (风扇)   -> PB10
 *
 *          工作原理：
 *          - 低电平触发型：GPIO输出低电平，继电器吸合（常用）
 *          - 高电平触发型：GPIO输出高电平，继电器吸合
 *          （本驱动默认使用低电平触发，可通过宏定义修改）
 ******************************************************************************
 */

#include "Relay.h"
#include "stm32f10x.h"

// 继电器触发方式配置
// 0 = 低电平触发（继电器模块IN端接收低电平时吸合）
// 1 = 高电平触发（继电器模块IN端接收高电平时吸合）
#define RELAY_TRIGGER_HIGH  1

// 继电器GPIO引脚配置
#define RELAY_GPIO_PORT     GPIOB
#define RELAY_GPIO_CLK      RCC_APB2Periph_GPIOB

// 继电器引脚定义（智能灯光系统仅使用RELAY_3，引脚为PB10）
static const uint16_t RELAY_PINS[RELAY_MAX] = {
    GPIO_Pin_12,  // RELAY_1（保留，未使用）
    GPIO_Pin_13,  // RELAY_2（保留，未使用）
    GPIO_Pin_10,  // RELAY_3（风扇，PB10）★ 已修改
    GPIO_Pin_15   // RELAY_4（保留，未使用）
};

// 继电器状态缓存（用于状态查询）
static uint8_t relay_states = 0x00;

/**
 * @brief  设置继电器GPIO输出电平（根据触发方式）
 * @param  pin：GPIO引脚
 * @param  state：继电器状态（RELAY_ON或RELAY_OFF）
 */
static void Relay_SetPin(uint16_t pin, RelayState_t state)
{
#if RELAY_TRIGGER_HIGH
    // 高电平触发：ON=高电平，OFF=低电平
    if (state == RELAY_ON)
    {
        GPIO_SetBits(RELAY_GPIO_PORT, pin);
    }
    else
    {
        GPIO_ResetBits(RELAY_GPIO_PORT, pin);
    }
#else
    // 低电平触发：ON=低电平，OFF=高电平
    if (state == RELAY_ON)
    {
        GPIO_ResetBits(RELAY_GPIO_PORT, pin);
    }
    else
    {
        GPIO_SetBits(RELAY_GPIO_PORT, pin);
    }
#endif
}

/**
 * @brief  初始化继电器模块
 * @note   配置GPIO为推挽输出，默认关闭所有继电器
 */
void Relay_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    uint8_t i;

    // 使能GPIOB时钟
    RCC_APB2PeriphClockCmd(RELAY_GPIO_CLK, ENABLE);

    // 配置所有继电器引脚为推挽输出
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    for (i = 0; i < RELAY_MAX; i++)
    {
        GPIO_InitStructure.GPIO_Pin = RELAY_PINS[i];
        GPIO_Init(RELAY_GPIO_PORT, &GPIO_InitStructure);
    }

    // 初始化所有继电器为关闭状态
    Relay_AllOff();
}

/**
 * @brief  开启指定继电器
 * @param  relay：继电器编号（RELAY_1 ~ RELAY_4）
 */
void Relay_On(Relay_t relay)
{
    if (relay >= RELAY_MAX) return;

    Relay_SetPin(RELAY_PINS[relay], RELAY_ON);
    relay_states |= (1 << relay);  // 更新状态缓存
}

/**
 * @brief  关闭指定继电器
 * @param  relay：继电器编号（RELAY_1 ~ RELAY_4）
 */
void Relay_Off(Relay_t relay)
{
    if (relay >= RELAY_MAX) return;

    Relay_SetPin(RELAY_PINS[relay], RELAY_OFF);
    relay_states &= ~(1 << relay);  // 更新状态缓存
}

/**
 * @brief  翻转指定继电器状态
 * @param  relay：继电器编号（RELAY_1 ~ RELAY_4）
 */
void Relay_Toggle(Relay_t relay)
{
    if (relay >= RELAY_MAX) return;

    if (Relay_GetState(relay) == RELAY_ON)
    {
        Relay_Off(relay);
    }
    else
    {
        Relay_On(relay);
    }
}

/**
 * @brief  设置指定继电器状态
 * @param  relay：继电器编号（RELAY_1 ~ RELAY_4）
 * @param  state：继电器状态（RELAY_ON或RELAY_OFF）
 */
void Relay_Set(Relay_t relay, RelayState_t state)
{
    if (state == RELAY_ON)
    {
        Relay_On(relay);
    }
    else
    {
        Relay_Off(relay);
    }
}

/**
 * @brief  获取指定继电器的当前状态
 * @param  relay：继电器编号（RELAY_1 ~ RELAY_4）
 * @return 继电器状态（RELAY_ON或RELAY_OFF）
 */
RelayState_t Relay_GetState(Relay_t relay)
{
    if (relay >= RELAY_MAX) return RELAY_OFF;

    return (relay_states & (1 << relay)) ? RELAY_ON : RELAY_OFF;
}

/**
 * @brief  批量设置所有继电器状态（使用位掩码）
 * @param  mask：位掩码，每一位对应一个继电器
 *               例如：0x05 (0b0101) = RELAY_1和RELAY_3开启，RELAY_2和RELAY_4关闭
 */
void Relay_SetAll(uint8_t mask)
{
    uint8_t i;
    for (i = 0; i < RELAY_MAX; i++)
    {
        if (mask & (1 << i))
        {
            Relay_On((Relay_t)i);
        }
        else
        {
            Relay_Off((Relay_t)i);
        }
    }
}

/**
 * @brief  获取所有继电器的当前状态（位掩码）
 * @return 位掩码，每一位对应一个继电器的状态
 */
uint8_t Relay_GetAll(void)
{
    return relay_states;
}

/**
 * @brief  开启所有继电器
 */
void Relay_AllOn(void)
{
    uint8_t i;
    for (i = 0; i < RELAY_MAX; i++)
    {
        Relay_On((Relay_t)i);
    }
}

/**
 * @brief  关闭所有继电器
 */
void Relay_AllOff(void)
{
    uint8_t i;
    for (i = 0; i < RELAY_MAX; i++)
    {
        Relay_Off((Relay_t)i);
    }
}

// ========== 应用场景函数（智能农场） ==========

/**
 * @brief  开启水泵（灌溉系统）
 */
void Relay_WaterPump_On(void)
{
    Relay_On(RELAY_1);
}

/**
 * @brief  关闭水泵
 */
void Relay_WaterPump_Off(void)
{
    Relay_Off(RELAY_1);
}

/**
 * @brief  开启补光灯（光照不足时补光）
 */
void Relay_Light_On(void)
{
    Relay_On(RELAY_2);
}

/**
 * @brief  关闭补光灯
 */
void Relay_Light_Off(void)
{
    Relay_Off(RELAY_2);
}

/**
 * @brief  开启风扇（降温通风）
 * @note   智能灯光系统风扇控制，引脚PB10，低电平触发继电器吸合
 */
void Relay_Fan_On(void)
{
    Relay_On(RELAY_3);
}

/**
 * @brief  关闭风扇
 * @note   高电平触发继电器断开，风扇停止
 */
void Relay_Fan_Off(void)
{
    Relay_Off(RELAY_3);
}

/**
 * @brief  开启加热器（保温）
 */
void Relay_Heater_On(void)
{
    Relay_On(RELAY_4);
}

/**
 * @brief  关闭加热器
 */
void Relay_Heater_Off(void)
{
    Relay_Off(RELAY_4);
}

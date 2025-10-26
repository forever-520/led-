/**
 ******************************************************************************
 * @file    HC-SR501.c
 * @brief   HC-SR501人体红外感应模块驱动实现
 * @note    HC-SR501是一款基于热释电效应的人体红外感应模块
 *          当检测到人体移动时，输出引脚会输出高电平信号
 ******************************************************************************
 */

#include "HC-SR501.h"

/**
 * @brief  初始化HC-SR501模块
 * @note   配置GPIO为浮空输入模式，正常逻辑
 *         HC-SR501检测到人体时输出高电平，未检测到时输出低电平
 */
void HC_SR501_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    // 使能GPIO时钟
    RCC_APB2PeriphClockCmd(HC_SR501_GPIO_CLK, ENABLE);

    // 配置GPIO为浮空输入模式（正常逻辑）
    GPIO_InitStructure.GPIO_Pin = HC_SR501_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;  // 浮空输入
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(HC_SR501_GPIO_PORT, &GPIO_InitStructure);
}

/**
 * @brief  读取HC-SR501传感器状态
 * @return 1：检测到人体（高电平）  0：未检测到人体（低电平）
 * @note   HC-SR501模块检测到人体时输出高电平，未检测到时输出低电平
 *         可用于人来灯亮、人走灯灭的自动控制场景
 */
uint8_t HC_SR501_Read(void)
{
    // 读取GPIO输入状态（正常逻辑）
    // HC-SR501检测到人体时输出高电平，未检测到时输出低电平
    if (GPIO_ReadInputDataBit(HC_SR501_GPIO_PORT, HC_SR501_GPIO_PIN) == Bit_SET)
    {
        return 1;  // 检测到人体（高电平）
    }
    else
    {
        return 0;  // 未检测到人体（低电平）
    }
}

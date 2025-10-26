/**
 ******************************************************************************
 * @file    HC-SR501.h
 * @brief   HC-SR501人体红外感应模块驱动头文件
 * @note    HC-SR501是一款基于热释电效应的人体红外感应模块
 *          输出高电平表示检测到人体，低电平表示未检测到
 ******************************************************************************
 */

#ifndef __HC_SR501_H
#define __HC_SR501_H

#include "stm32f10x.h"
#include <stdint.h>

// HC-SR501连接引脚定义（智能灯光系统使用PB5，避免与步进电机冲突）
#define HC_SR501_GPIO_PORT    GPIOB 
#define HC_SR501_GPIO_PIN     GPIO_Pin_5     // 修改为PB5（原PB12与步进电机IN1冲突）
#define HC_SR501_GPIO_CLK     RCC_APB2Periph_GPIOB

/**
 * @brief  初始化HC-SR501模块
 * @note   配置GPIO为上拉输入模式
 */
void HC_SR501_Init(void);

/**
 * @brief  读取HC-SR501传感器状态
 * @return 1：检测到人体  0：未检测到人体
 * @note   高电平表示有人，低电平表示无人
 */
uint8_t HC_SR501_Read(void);

#endif /* __HC_SR501_H */

/**
 ******************************************************************************
 * @file    Serial.h
 * @brief   串口通信驱动头文件
 * @note    提供USART1和USART2的初始化及数据收发功能
 *          USART1通常用于调试输出和数据监控
 *          USART2通常用于与ESP8266、语音模块等外设通信
 ******************************************************************************
 */

#ifndef __SERIAL_H
#define __SERIAL_H

#include <stdio.h>
#include <stdint.h>

/* ============================================================================
   USART1 相关函数（调试串口）
   ============================================================================ */

/**
 * @brief  初始化串口1
 * @param  无
 * @retval 无
 * @note   配置波特率、数据位、停止位、校验位
 *         使能接收中断，支持printf重定向
 */
void Serial_Init(void);

/**
 * @brief  串口1发送单个字节
 * @param  Byte: 要发送的字节数据
 * @retval 无
 */
void Serial_SendByte(uint8_t Byte);

/**
 * @brief  串口1发送字节数组
 * @param  Array: 字节数组指针
 * @param  Length: 数组长度
 * @retval 无
 */
void Serial_SendArray(const uint8_t *Array, uint16_t Length);

/**
 * @brief  串口1发送字符串
 * @param  String: 字符串指针（以'\0'结尾）
 * @retval 无
 */
void Serial_SendString(const char *String);

/**
 * @brief  串口1发送数字
 * @param  Number: 要发送的数字
 * @param  Length: 数字长度（位数）
 * @retval 无
 * @note   以ASCII字符形式发送数字
 */
void Serial_SendNumber(uint32_t Number, uint8_t Length);

/**
 * @brief  串口1格式化输出（类似printf）
 * @param  format: 格式化字符串
 * @param  ...: 可变参数列表
 * @retval 无
 * @note   支持%d、%s、%x等格式化输出
 */
void Serial_Printf(char *format, ...);

/**
 * @brief  获取串口1接收标志
 * @param  无
 * @retval 1: 有新数据接收  0: 无新数据
 */
uint8_t Serial_GetRxFlag(void);

/**
 * @brief  获取串口1接收到的数据
 * @param  无
 * @retval 接收到的字节数据
 * @note   读取后会清除接收标志
 */
uint8_t Serial_GetRxData(void);

/* ============================================================================
   USART2 相关函数（外设通信串口）
   ============================================================================ */

/**
 * @brief  初始化串口2
 * @param  无
 * @retval 无
 * @note   配置波特率、数据位、停止位、校验位
 *         使能接收中断，用于ESP8266、语音模块等外设通信
 */
void Serial2_Init(void);

/**
 * @brief  串口2发送单个字节
 * @param  Byte: 要发送的字节数据
 * @retval 无
 */
void Serial2_SendByte(uint8_t Byte);

/**
 * @brief  串口2发送字符串
 * @param  String: 字符串指针（以'\0'结尾）
 * @retval 无
 */
void Serial2_SendString(const char *String);

/**
 * @brief  串口2格式化输出（类似printf）
 * @param  format: 格式化字符串
 * @param  ...: 可变参数列表
 * @retval 无
 * @note   支持%d、%s、%x等格式化输出
 */
void Serial2_Printf(char *format, ...);

#endif

/**
 ******************************************************************************
 * @file    OLED.h
 * @brief   OLED显示屏驱动头文件
 * @note    支持128x64分辨率OLED屏幕，使用I2C/SPI通信
 *          提供字符、字符串、数字等多种显示功能
 ******************************************************************************
 */

#ifndef __OLED_H
#define __OLED_H

/**
 * @brief  初始化OLED显示屏
 * @param  无
 * @retval 无
 * @note   配置OLED控制器，清空显示缓存
 */
void OLED_Init(void);

/**
 * @brief  清空OLED屏幕显示
 * @param  无
 * @retval 无
 * @note   将整个屏幕清空为黑色
 */
void OLED_Clear(void);

/**
 * @brief  在OLED屏幕指定位置显示单个字符
 * @param  Line: 行位置（1-4）
 * @param  Column: 列位置（1-16）
 * @param  Char: 要显示的字符
 * @retval 无
 * @note   使用8x16字体，一行可显示16个字符，共4行
 */
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char);

/**
 * @brief  在OLED屏幕指定位置显示字符串
 * @param  Line: 行位置（1-4）
 * @param  Column: 列位置（1-16）
 * @param  String: 要显示的字符串指针
 * @retval 无
 * @note   字符串超出屏幕范围将不显示
 */
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String);

/**
 * @brief  在OLED屏幕指定位置显示无符号数字
 * @param  Line: 行位置（1-4）
 * @param  Column: 列位置（1-16）
 * @param  Number: 要显示的无符号数字（0-4294967295）
 * @param  Length: 显示长度（位数）
 * @retval 无
 * @note   不足位数时前面补0，超出位数时只显示低位
 */
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);

/**
 * @brief  在OLED屏幕指定位置显示有符号数字
 * @param  Line: 行位置（1-4）
 * @param  Column: 列位置（1-16）
 * @param  Number: 要显示的有符号数字（-2147483648 ~ 2147483647）
 * @param  Length: 显示长度（位数，不包含符号位）
 * @retval 无
 * @note   负数会显示负号，正数不显示符号
 */
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length);

/**
 * @brief  在OLED屏幕指定位置显示十六进制数字
 * @param  Line: 行位置（1-4）
 * @param  Column: 列位置（1-16）
 * @param  Number: 要显示的数字
 * @param  Length: 显示长度（位数）
 * @retval 无
 * @note   以十六进制格式显示，使用大写字母A-F
 */
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);

/**
 * @brief  在OLED屏幕指定位置显示二进制数字
 * @param  Line: 行位置（1-4）
 * @param  Column: 列位置（1-16）
 * @param  Number: 要显示的数字
 * @param  Length: 显示长度（位数）
 * @retval 无
 * @note   以二进制格式显示，只显示0和1
 */
void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);

#endif

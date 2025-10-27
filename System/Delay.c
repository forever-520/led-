/**
 ******************************************************************************
 * @file    Delay.c
 * @brief   延时功能模块实现
 * @note    使用STM32的SysTick系统定时器实现精确延时
 *          SysTick是ARM Cortex-M3内核的24位递减定时器
 ******************************************************************************
 */

#include "stm32f10x.h"

/**
  * @brief  微秒级延时
  * @param  xus 延时时长，范围：0~233015（微秒）
  * @retval 无
  * @note   使用SysTick定时器实现精确延时
  *         系统时钟为72MHz，每个时钟周期约13.89ns
  *         因此1微秒需要72个时钟周期
  */
void Delay_us(uint32_t xus)
{
	SysTick->LOAD = 72 * xus;                   // 设置定时器重装值（72MHz系统时钟，1us=72个时钟周期）
	SysTick->VAL = 0x00;                        // 清空当前计数值，写任意值都会清零
	SysTick->CTRL = 0x00000005;                 // 设置时钟源为HCLK（72MHz），启动定时器
	                                            // bit0=1: 使能定时器, bit2=1: 时钟源为HCLK
	while(!(SysTick->CTRL & 0x00010000));       // 等待计数到0（bit16为COUNTFLAG，计数到0时自动置1）
	SysTick->CTRL = 0x00000004;                 // 关闭定时器（bit0=0）
}

/**
  * @brief  毫秒级延时
  * @param  xms 延时时长，范围：0~4294967295（毫秒）
  * @retval 无
  * @note   通过循环调用Delay_us实现毫秒级延时
  *         每次循环延时1000微秒（1毫秒）
  */
void Delay_ms(uint32_t xms)
{
	while(xms--)  // 循环xms次
	{
		Delay_us(1000);  // 每次延时1000微秒（1毫秒）
	}
}

/**
  * @brief  秒级延时
  * @param  xs 延时时长，范围：0~4294967295（秒）
  * @retval 无
  * @note   通过循环调用Delay_ms实现秒级延时
  *         每次循环延时1000毫秒（1秒）
  */
void Delay_s(uint32_t xs)
{
	while(xs--)  // 循环xs次
	{
		Delay_ms(1000);  // 每次延时1000毫秒（1秒）
	}
} 

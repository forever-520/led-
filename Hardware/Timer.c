/**
 ******************************************************************************
 * @file    Timer.c
 * @brief   定时计时功能实现
 * @note    使用TIM4定时器，每秒产生一次中断，实现时分秒计时
 *          支持时间设置和复位功能
 ******************************************************************************
 */

#include "stm32f10x.h"

// 时间变量
static uint8_t Hour = 0;    // 小时（0-23）
static uint8_t Minute = 0;  // 分钟（0-59）
static uint8_t Second = 0;  // 秒（0-59）

/**
 * @brief  初始化定时器用于计时功能
 * @note   使用TIM4，配置为每秒产生一次中断
 *         STM32F103C8T6系统时钟72MHz，APB1时钟36MHz，TIM4时钟倍频后为72MHz
 *         预分频器：7200-1，计数器：10000-1
 *         定时时间 = (预分频+1) * (计数值+1) / 时钟频率 = 7200 * 10000 / 72000000 = 1秒
 */
void Timer_Init(void)
{
	// 1. 使能TIM4时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);

	// 2. 配置时基单元
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
	TIM_TimeBaseStructure.TIM_Period = 10000 - 1;         // 自动重装载值（计数到10000）
	TIM_TimeBaseStructure.TIM_Prescaler = 7200 - 1;       // 预分频器（72MHz / 7200 = 10kHz）
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  // 向上计数
	TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure);

	// 3. 使能更新中断
	TIM_ITConfig(TIM4, TIM_IT_Update, ENABLE);

	// 4. 配置NVIC
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = TIM4_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;  // 抢占优先级2
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;         // 响应优先级1
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);

	// 5. 启动定时器
	TIM_Cmd(TIM4, ENABLE);
}

/**
 * @brief  获取当前计时的小时数
 * @return 小时数（0-23）
 */
uint8_t Timer_GetHour(void)
{
	return Hour;
}

/**
 * @brief  获取当前计时的分钟数
 * @return 分钟数（0-59）
 */
uint8_t Timer_GetMinute(void)
{
	return Minute;
}

/**
 * @brief  获取当前计时的秒数
 * @return 秒数（0-59）
 */
uint8_t Timer_GetSecond(void)
{
	return Second;
}

/**
 * @brief  设置当前时间
 * @param  hour 小时（0-23）
 * @param  minute 分钟（0-59）
 * @param  second 秒（0-59）
 */
void Timer_SetTime(uint8_t hour, uint8_t minute, uint8_t second)
{
	Hour = hour % 24;
	Minute = minute % 60;
	Second = second % 60;
}

/**
 * @brief  重置计时器为00:00:00
 */
void Timer_Reset(void)
{
	Hour = 0;
	Minute = 0;
	Second = 0;
}

/**
 * @brief  TIM4中断服务函数
 * @note   每秒执行一次，更新时分秒
 */
void TIM4_IRQHandler(void)
{
	// 检查是否是更新中断
	if (TIM_GetITStatus(TIM4, TIM_IT_Update) == SET)
	{
		// 秒加1
		Second++;

		// 秒溢出处理
		if (Second >= 60)
		{
			Second = 0;
			Minute++;

			// 分溢出处理
			if (Minute >= 60)
			{
				Minute = 0;
				Hour++;

				// 小时溢出处理（24小时制）
				if (Hour >= 24)
				{
					Hour = 0;
				}
			}
		}

		// 清除中断标志位
		TIM_ClearITPendingBit(TIM4, TIM_IT_Update);
	}
}

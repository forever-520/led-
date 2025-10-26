/**
 ******************************************************************************
 * @file    LED.c
 * @brief   LED驱动实现
 * @note    支持2个LED，低电平点亮，高电平熄灭（共阳极连接）
 *          LED1冷光：PA6 (TIM3_CH1)
 *          LED2暖光：PA0 (TIM2_CH1)
 ******************************************************************************
 */

#include "stm32f10x.h"                  // Device header
#include "LED.h"

/**
 * @brief  初始化LED的GPIO
 * @note   配置PA6和PA5为推挽输出，默认输出高电平（LED熄灭）
 */
void LED_Init(void)
{
	// 使能GPIOA时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;           // 推挽输出模式
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_5;     // 配置PA6和PA5
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	// 默认熄灭LED（输出高电平）
	GPIO_SetBits(GPIOA, GPIO_Pin_6 | GPIO_Pin_5);
}

/**
 * @brief  点亮LED1
 * @note   输出低电平点亮LED（共阳极连接方式）
 */
void LED1_ON(void)
{
	GPIO_ResetBits(GPIOA, GPIO_Pin_6);  // 输出低电平
}

/**
 * @brief  熄灭LED1
 * @note   输出高电平熄灭LED
 */
void LED1_OFF(void)
{
	GPIO_SetBits(GPIOA, GPIO_Pin_6);  // 输出高电平
}

/**
 * @brief  翻转LED1状态
 * @note   如果LED1当前点亮，则熄灭；如果熄灭，则点亮
 */
void LED1_Turn(void)
{
	if (GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_6) == 0)  // 当前为低电平（点亮）
	{
		GPIO_SetBits(GPIOA, GPIO_Pin_6);    // 输出高电平（熄灭）
	}
	else  // 当前为高电平（熄灭）
	{
		GPIO_ResetBits(GPIOA, GPIO_Pin_6);  // 输出低电平（点亮）
	}
}

/**
 * @brief  点亮LED2
 * @note   输出低电平点亮LED（共阳极连接方式）
 */
void LED2_ON(void)
{
	GPIO_ResetBits(GPIOA, GPIO_Pin_5);  // 输出低电平
}

/**
 * @brief  熄灭LED2
 * @note   输出高电平熄灭LED
 */
void LED2_OFF(void)
{
	GPIO_SetBits(GPIOA, GPIO_Pin_5);  // 输出高电平
}

/**
 * @brief  翻转LED2状态
 * @note   如果LED2当前点亮，则熄灭；如果熄灭，则点亮
 */
void LED2_Turn(void)
{
	if (GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_5) == 0)  // 当前为低电平（点亮）
	{
		GPIO_SetBits(GPIOA, GPIO_Pin_5);    // 输出高电平（熄灭）
	}
	else  // 当前为高电平（熄灭）
	{
		GPIO_ResetBits(GPIOA, GPIO_Pin_5);  // 输出低电平（点亮）
	}
}

// 全局变量：记录当前LED状态
static LEDMode_t current_led_mode = LED_OFF;
static uint8_t current_brightness = 0;

/**
 * @brief  初始化LED的PWM调光功能（双通道）
 * @note   TIM3_CH1（PA6）- LED1冷光
 *         TIM2_CH1（PA0）- LED2暖光
 *         PWM频率：1kHz，占空比可调范围：0-100%
 */
void LED_PWM_Init(void)
{
	// 使能时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3 | RCC_APB1Periph_TIM2, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

	// 配置PA6(TIM3_CH1)和PA0(TIM2_CH1)为复用推挽输出
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;      // 复用推挽输出
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_0;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	// 配置TIM3时基单元（LED1冷光）
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructure.TIM_Period = 100 - 1;        // ARR=100（PWM分辨率0-100）
	TIM_TimeBaseInitStructure.TIM_Prescaler = 720 - 1;     // PSC预分频器（72MHz/720=100kHz，100kHz/100=1kHz）
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStructure);

	// 配置TIM2时基单元（LED2暖光）
	TIM_TimeBaseInitStructure.TIM_Period = 100 - 1;
	TIM_TimeBaseInitStructure.TIM_Prescaler = 720 - 1;
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);

	// 配置TIM3_CH1为PWM模式（LED1冷光PA6）
	TIM_OCInitTypeDef TIM_OCInitStructure;
	TIM_OCStructInit(&TIM_OCInitStructure);
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;      // 高电平有效（共阳极LED需要反逻辑）
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStructure.TIM_Pulse = 100;                           // 初始占空比100（LED熄灭）
	TIM_OC1Init(TIM3, &TIM_OCInitStructure);

	// 配置TIM2_CH1为PWM模式（LED2暖光PA0）
	TIM_OCInitStructure.TIM_Pulse = 100;                           // 初始占空比100（LED熄灭）
	TIM_OC1Init(TIM2, &TIM_OCInitStructure);

	// 启动定时器
	TIM_Cmd(TIM3, ENABLE);
	TIM_Cmd(TIM2, ENABLE);

	// 初始化状态
	current_led_mode = LED_OFF;
	current_brightness = 0;
}

/**
 * @brief  设置LED模式和亮度
 * @param  mode: LED模式（LED_OFF/LED_COLD/LED_WARM/LED_MIX）
 * @param  brightness: 亮度值，范围0-100（0表示熄灭，100表示最亮）
 * @note   支持4种LED模式：
 *         - LED_OFF: 两个LED都关闭
 *         - LED_COLD: 只开启冷光LED1（PA6）
 *         - LED_WARM: 只开启暖光LED2（PA5）
 *         - LED_MIX: 同时开启冷光和暖光（混合光）
 */
void LED_SetMode(LEDMode_t mode, uint8_t brightness)
{
	// 限制亮度范围在0-100之间
	if (brightness > 100)
	{
		brightness = 100;
	}

	// 共阳极LED：PWM值越大，LED越暗；PWM值越小，LED越亮
	// 因此需要反转：实际PWM = 100 - brightness
	uint8_t pwm_value = 100 - brightness;

	switch (mode)
	{
		case LED_OFF:
			// 关闭两个LED（共阳极：PWM=100表示关闭）
			TIM_SetCompare1(TIM3, 100);  // LED1冷光关闭
			TIM_SetCompare1(TIM2, 100);  // LED2暖光关闭
			break;

		case LED_COLD:
			// 纯冷光：只开启LED1（PA6/TIM3_CH1）
			TIM_SetCompare1(TIM3, pwm_value);  // LED1冷光：反转后的PWM
			TIM_SetCompare1(TIM2, 100);        // LED2暖光关闭
			break;

		case LED_WARM:
			// 纯暖光：只开启LED2（PA0/TIM2_CH1）
			TIM_SetCompare1(TIM3, 100);        // LED1冷光关闭
			TIM_SetCompare1(TIM2, pwm_value);  // LED2暖光：反转后的PWM
			break;

		case LED_MIX:
			// 混合光：两个LED同时开启，亮度相同
			TIM_SetCompare1(TIM3, pwm_value);  // LED1冷光：反转后的PWM
			TIM_SetCompare1(TIM2, pwm_value);  // LED2暖光：反转后的PWM
			break;

		default:
			// 默认关闭
			TIM_SetCompare1(TIM3, 100);
			TIM_SetCompare1(TIM2, 100);
			break;
	}

	// 更新全局状态
	current_led_mode = mode;
	current_brightness = brightness;
}

/**
 * @brief  设置LED亮度（不改变模式）
 * @param  brightness：亮度值，范围0-100
 * @note   使用当前LED模式，只调节亮度
 */
void LED_SetBrightness(uint8_t brightness)
{
	LED_SetMode(current_led_mode, brightness);
}

/**
 * @brief  获取当前LED模式
 * @return 当前LED模式
 */
LEDMode_t LED_GetMode(void)
{
	return current_led_mode;
}

/**
 * @brief  获取当前LED亮度
 * @return 当前亮度值（0-100）
 */
uint8_t LED_GetBrightness(void)
{
	return current_brightness;
}

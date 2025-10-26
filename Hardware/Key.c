/**
 ******************************************************************************
 * @file    Key.c
 * @brief   按键驱动实现
 * @note    支持4个独立按键，带消抖处理和长按检测
 *          按键1（K1）：PB1  - 模式切换
 *          按键2（K2）：PB11 - LED模式切换
 *          按键3（K3）：PA4  - 亮度调节
 *          按键4（K4）：PA7  - 风扇控制
 *          按键按下时为低电平（上拉输入模式）
 ******************************************************************************
 */

#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "Key.h"

/**
 * @brief  按键状态结构体（每个按键独立状态）
 */
typedef struct {
	uint8_t last_state;      // 上一次按键状态（0:按下 1:释放）
	uint16_t hold_count;     // 按键按下持续计数
	uint8_t long_reported;   // 长按是否已上报（0:未上报 1:已上报）
} KeyState_t;

// 4个按键的独立状态
static KeyState_t key_states[4] = {0};

/**
 * @brief  初始化按键GPIO
 * @note   配置4个按键为上拉输入模式，按键未按下时为高电平
 */
void Key_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	// 使能GPIOA和GPIOB时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB, ENABLE);

	// 配置GPIOB（PB1和PB11）
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;              // 上拉输入模式
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_11;    // PB1（K1）和PB11（K2）
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	// 配置GPIOA（PA4和PA7）
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_7;     // PA4（K3）和PA7（K4）
	GPIO_Init(GPIOA, &GPIO_InitStructure);
}

/**
 * @brief  检测按键按下并返回按键编号（兼容旧接口）
 * @return 按键编号：0（无按键）、1（K1）、2（K2）、3（K3）、4（K4）
 * @note   仅返回按键编号，不区分长按/短按
 */
uint8_t Key_GetNum(void)
{
	KeyEvent_t event = Key_Scan();
	return event.key_num;
}

/**
 * @brief  扫描按键并返回按键事件（支持长按判断）
 * @return KeyEvent_t 结构体，包含按键编号和类型（短按/长按）
 * @note   短按：按键释放后返回（按下时间<500ms）
 *         长按：按键持续按下500ms时立即触发
 *         消抖：通过定时器调用（20ms间隔）实现，无需额外延时
 *         优先级：K1 > K2 > K3 > K4
 *         多键处理：忽略后续按键，只处理第一个检测到的按键
 */
KeyEvent_t Key_Scan(void)
{
	KeyEvent_t event = {KEY_NONE, KEY_TYPE_SHORT};
	const uint16_t LONG_PRESS_THRESHOLD = 25;  // 长按阈值：500ms（25次 * 20ms）

	// 按键扫描表：按键编号、GPIO端口、GPIO引脚
	struct {
		uint8_t key_num;
		GPIO_TypeDef* port;
		uint16_t pin;
	} key_table[4] = {
		{KEY_K1, GPIOB, GPIO_Pin_1},   // K1：PB1
		{KEY_K2, GPIOB, GPIO_Pin_11},  // K2：PB11
		{KEY_K3, GPIOA, GPIO_Pin_4},   // K3：PA4
		{KEY_K4, GPIOA, GPIO_Pin_7}    // K4：PA7
	};

	// 遍历4个按键
	for (uint8_t i = 0; i < 4; i++)
	{
		uint8_t current_state = GPIO_ReadInputDataBit(key_table[i].port, key_table[i].pin);

		// 检测按键按下（下降沿）
		if (current_state == 0 && key_states[i].last_state == 1)
		{
			// 按键刚按下
			key_states[i].hold_count = 0;
			key_states[i].long_reported = 0;
		}
		// 按键持续按下
		else if (current_state == 0 && key_states[i].last_state == 0)
		{
			key_states[i].hold_count++;

			// 达到长按阈值且未上报
			if (key_states[i].hold_count >= LONG_PRESS_THRESHOLD && !key_states[i].long_reported)
			{
				key_states[i].long_reported = 1;
				event.key_num = key_table[i].key_num;
				event.key_type = KEY_TYPE_LONG;
				key_states[i].last_state = current_state;
				return event;  // 长按立即返回
			}
		}
		// 检测按键释放（上升沿）
		else if (current_state == 1 && key_states[i].last_state == 0)
		{
			// 按键释放：如果未触发长按，则为短按
			if (!key_states[i].long_reported)
			{
				event.key_num = key_table[i].key_num;
				event.key_type = KEY_TYPE_SHORT;
				key_states[i].last_state = current_state;
				return event;  // 短按释放后返回
			}
			// 长按已触发，释放时不再返回事件
		}

		// 更新状态
		key_states[i].last_state = current_state;
	}

	return event;  // 无按键事件
}

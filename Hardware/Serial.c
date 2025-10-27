/**
 ******************************************************************************
 * @file    Serial.c
 * @brief   串口通信驱动实现（支持双串口：USART1和USART2）
 * @note    USART1：用于调试输出和ESP8266通信，波特率115200
 *          USART2：用于SU03T语音识别模块通信，波特率9600
 *          采用环形缓冲区实现非阻塞接收
 ******************************************************************************
 */

#include "stm32f10x.h"
#include "Serial.h"
#include "SU03T.h"
#include <stdarg.h>
#include <stdio.h>

// 串口1接收缓冲区大小
#define SERIAL_RX_BUFFER_SIZE 256U

// 串口1接收环形缓冲区
static volatile uint8_t Serial_RxBuffer[SERIAL_RX_BUFFER_SIZE];  // 数据缓冲区
static volatile uint16_t Serial_RxHead = 0U;                     // 写指针（中断写入）
static volatile uint16_t Serial_RxTail = 0U;                     // 读指针（主程序读取）

/**
 * @brief  计算整数的幂次方（内部辅助函数）
 * @param  X 底数
 * @param  Y 指数
 * @return X的Y次方
 */
static uint32_t Serial_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1U;
	while (Y-- != 0U)
	{
		Result *= X;
	}
	return Result;
}

/**
 * @brief  初始化串口1（USART1）
 * @note   配置参数：
 *         - 波特率：115200
 *         - 数据位：8位
 *         - 停止位：1位
 *         - 校验位：无
 *         - 硬件流控：无
 *         - 引脚：PA9(TX), PA10(RX)
 *         - 使能接收中断
 */
void Serial_Init(void)
{
	// 使能USART1和GPIOA时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

	// 配置PA9为USART1_TX（复用推挽输出）
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	// 配置PA10为USART1_RX（上拉输入）
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	// 配置USART1参数
	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate = 115200;                           // 波特率115200
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;        // 收发模式
	USART_InitStructure.USART_Parity = USART_Parity_No;                    // 无校验
	USART_InitStructure.USART_StopBits = USART_StopBits_1;                 // 1位停止位
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;            // 8位数据位
	USART_Init(USART1, &USART_InitStructure);

	// 使能USART1接收中断
	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

	// 配置NVIC中断优先级
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;  // 抢占优先级1
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;         // 响应优先级1
	NVIC_Init(&NVIC_InitStructure);

	// 使能USART1
	USART_Cmd(USART1, ENABLE);
}

/**
 * @brief  串口1发送单个字节
 * @param  Byte 要发送的字节数据
 * @note   阻塞等待发送完成
 */
void Serial_SendByte(uint8_t Byte)
{
	USART_SendData(USART1, Byte);  // 发送数据
	// 等待发送完成（TXE标志位置1）
	while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET)
	{
	}
	// 注释掉转发到串口2，因为串口1和串口2波特率不同（115200 vs 9600）
	// Serial2_SendByte(Byte);
}

/**
 * @brief  串口1发送字节数组
 * @param  Array 要发送的数组指针
 * @param  Length 数组长度
 */
void Serial_SendArray(const uint8_t *Array, uint16_t Length)
{
	for (uint16_t i = 0U; i < Length; i++)
	{
		Serial_SendByte(Array[i]);  // 逐字节发送
	}
}

/**
 * @brief  串口1发送字符串
 * @param  String 要发送的字符串指针（以'\0'结尾）
 */
void Serial_SendString(const char *String)
{
	// 逐字符发送直到遇到结束符
	while (*String != '\0')
	{
		Serial_SendByte((uint8_t)(*String));
		String++;
	}
}

/**
 * @brief  串口1发送数字（十进制）
 * @param  Number 要发送的数字
 * @param  Length 要发送的位数
 */
void Serial_SendNumber(uint32_t Number, uint8_t Length)
{
	// 从高位到低位逐位发送
	for (uint8_t i = 0U; i < Length; i++)
	{
		uint8_t digit = (uint8_t)(Number / Serial_Pow(10U, (uint32_t)(Length - i - 1U)) % 10U);
		Serial_SendByte((uint8_t)('0' + digit));  // 转换为ASCII字符发送
	}
}

/**
 * @brief  重定向printf函数到串口1
 * @param  ch 要输出的字符
 * @param  f 文件指针（未使用）
 * @return 输出的字符
 * @note   重写fputc后，printf、puts等函数会输出到串口1
 */
int fputc(int ch, FILE *f)
{
	(void)f;
	Serial_SendByte((uint8_t)ch);
	return ch;
}

/**
 * @brief  串口1格式化输出（类似printf）
 * @param  format 格式化字符串
 * @param  ... 可变参数列表
 * @note   使用示例：Serial_Printf("temp=%d, humi=%d\r\n", temp, humi);
 */
void Serial_Printf(char *format, ...)
{
	char String[100];
	va_list arg;
	va_start(arg, format);
	vsnprintf(String, sizeof(String), format, arg);  // 格式化字符串
	va_end(arg);
	Serial_SendString(String);  // 发送格式化后的字符串
}

/**
 * @brief  检查串口1接收缓冲区是否有数据
 * @return 1：有数据，0：无数据
 */
uint8_t Serial_GetRxFlag(void)
{
	return (Serial_RxHead != Serial_RxTail) ? 1U : 0U;
}

/**
 * @brief  从串口1接收缓冲区读取一个字节
 * @return 接收到的字节数据，缓冲区空时返回0
 */
uint8_t Serial_GetRxData(void)
{
	// 检查缓冲区是否为空
	if (Serial_RxHead == Serial_RxTail)
	{
		return 0U;  // 缓冲区空
	}

	// 从缓冲区读取数据
	uint8_t data = Serial_RxBuffer[Serial_RxTail];
	Serial_RxTail = (uint16_t)((Serial_RxTail + 1U) % SERIAL_RX_BUFFER_SIZE);  // 更新读指针
	return data;
}

/**
 * @brief  串口1中断服务函数
 * @note   接收数据存入环形缓冲区
 *         使用环形缓冲区实现非阻塞接收，防止数据丢失
 */
void USART1_IRQHandler(void)
{
	// 检查是否是接收中断
	if (USART_GetITStatus(USART1, USART_IT_RXNE) == SET)
	{
		// 读取接收到的数据
		uint8_t data = (uint8_t)USART_ReceiveData(USART1);

		// 计算下一个写位置
		uint16_t next_head = (uint16_t)((Serial_RxHead + 1U) % SERIAL_RX_BUFFER_SIZE);

		// 检查缓冲区是否已满
		if (next_head != Serial_RxTail)
		{
			// 缓冲区未满，存入数据
			Serial_RxBuffer[Serial_RxHead] = data;
			Serial_RxHead = next_head;  // 更新写指针
		}
		// 缓冲区满时，丢弃新数据

		// 注释掉转发到串口2，因为串口1和串口2波特率不同（115200 vs 9600）
		// Serial2_SendByte(data);

		// 清除中断标志位
		USART_ClearITPendingBit(USART1, USART_IT_RXNE);
	}
}

/**
 * @brief  初始化串口2（USART2）
 * @note   配置参数：
 *         - 波特率：9600（SU03T语音模块要求）
 *         - 数据位：8位
 *         - 停止位：1位
 *         - 校验位：无
 *         - 硬件流控：无
 *         - 引脚：PA2(TX), PA3(RX)
 *         - 使能接收中断（用于接收语音模块命令）
 */
void Serial2_Init(void)
{
	// 使能USART2和GPIOA时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

	// 配置PA2为USART2_TX（复用推挽输出）
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	// 配置PA3为USART2_RX（上拉输入）
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	// 配置USART2参数
	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate = 9600;  // SU03T语音模块波特率：9600
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;        // 收发模式
	USART_InitStructure.USART_Parity = USART_Parity_No;                    // 无校验
	USART_InitStructure.USART_StopBits = USART_StopBits_1;                 // 1位停止位
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;            // 8位数据位
	USART_Init(USART2, &USART_InitStructure);

	// 使能USART2接收中断（用于接收语音模块命令）
	USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);

	// 配置NVIC中断优先级
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;  // 抢占优先级2
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;         // 响应优先级2
	NVIC_Init(&NVIC_InitStructure);

	// 使能USART2
	USART_Cmd(USART2, ENABLE);
}

/**
 * @brief  串口2发送单个字节
 * @param  Byte 要发送的字节数据
 * @note   阻塞等待发送完成
 */
void Serial2_SendByte(uint8_t Byte)
{
	USART_SendData(USART2, Byte);  // 发送数据
	// 等待发送完成（TXE标志位置1）
	while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET)
	{
	}
}

/**
 * @brief  串口2发送字符串
 * @param  String 要发送的字符串指针（以'\0'结尾）
 */
void Serial2_SendString(const char *String)
{
	// 逐字符发送直到遇到结束符
	while (*String != '\0')
	{
		Serial2_SendByte((uint8_t)(*String));
		String++;
	}
}

/**
 * @brief  串口2格式化输出（类似printf）
 * @param  format 格式化字符串
 * @param  ... 可变参数列表
 */
void Serial2_Printf(char *format, ...)
{
	char String[100];
	va_list arg;
	va_start(arg, format);
	vsnprintf(String, sizeof(String), format, arg);  // 格式化字符串
	va_end(arg);
	Serial2_SendString(String);  // 发送格式化后的字符串
}

/**
 * @brief  串口2中断服务函数
 * @note   接收SU03T语音模块发送的命令
 *         接收到的数据通过SU03T_RxCallback()函数处理
 */
void USART2_IRQHandler(void)
{
	// 检查是否是接收中断
	if (USART_GetITStatus(USART2, USART_IT_RXNE) == SET)
	{
		// 读取接收到的数据
		uint8_t data = (uint8_t)USART_ReceiveData(USART2);

		// 调用SU03T模块回调函数处理语音指令
		// 调试打印已关闭，如需调试可取消注释下一行
		// Serial_Printf("[USART2 RX] 0x%02X\r\n", data);
		SU03T_RxCallback(data);

		// 清除中断标志位
		USART_ClearITPendingBit(USART2, USART_IT_RXNE);
	}
}

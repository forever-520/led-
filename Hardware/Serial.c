#include "stm32f10x.h"
#include "Serial.h"
#include "SU03T.h"
#include <stdarg.h>
#include <stdio.h>

#define SERIAL_RX_BUFFER_SIZE 256U

static volatile uint8_t Serial_RxBuffer[SERIAL_RX_BUFFER_SIZE];
static volatile uint16_t Serial_RxHead = 0U;
static volatile uint16_t Serial_RxTail = 0U;

static uint32_t Serial_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1U;
	while (Y-- != 0U)
	{
		Result *= X;
	}
	return Result;
}

void Serial_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate = 115200;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_Init(USART1, &USART_InitStructure);

	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_Init(&NVIC_InitStructure);

	USART_Cmd(USART1, ENABLE);
}

void Serial_SendByte(uint8_t Byte)
{
	USART_SendData(USART1, Byte);
	while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET)
	{
	}
	// 注释掉转发到串口2，因为串口1和串口2波特率不同（115200 vs 9600）
	// Serial2_SendByte(Byte);
}

void Serial_SendArray(const uint8_t *Array, uint16_t Length)
{
	for (uint16_t i = 0U; i < Length; i++)
	{
		Serial_SendByte(Array[i]);
	}
}

void Serial_SendString(const char *String)
{
	while (*String != '\0')
	{
		Serial_SendByte((uint8_t)(*String));
		String++;
	}
}

void Serial_SendNumber(uint32_t Number, uint8_t Length)
{
	for (uint8_t i = 0U; i < Length; i++)
	{
	uint8_t digit = (uint8_t)(Number / Serial_Pow(10U, (uint32_t)(Length - i - 1U)) % 10U);
		Serial_SendByte((uint8_t)('0' + digit));
	}
}

int fputc(int ch, FILE *f)
{
	(void)f;
	Serial_SendByte((uint8_t)ch);
	return ch;
}

void Serial_Printf(char *format, ...)
{
	char String[100];
	va_list arg;
	va_start(arg, format);
	vsnprintf(String, sizeof(String), format, arg);
	va_end(arg);
	Serial_SendString(String);
}

uint8_t Serial_GetRxFlag(void)
{
	return (Serial_RxHead != Serial_RxTail) ? 1U : 0U;
}

uint8_t Serial_GetRxData(void)
{
	if (Serial_RxHead == Serial_RxTail)
	{
		return 0U;
	}

	uint8_t data = Serial_RxBuffer[Serial_RxTail];
	Serial_RxTail = (uint16_t)((Serial_RxTail + 1U) % SERIAL_RX_BUFFER_SIZE);
	return data;
}

void USART1_IRQHandler(void)
{
	if (USART_GetITStatus(USART1, USART_IT_RXNE) == SET)
	{
		uint8_t data = (uint8_t)USART_ReceiveData(USART1);
		uint16_t next_head = (uint16_t)((Serial_RxHead + 1U) % SERIAL_RX_BUFFER_SIZE);

		if (next_head != Serial_RxTail)
		{
			Serial_RxBuffer[Serial_RxHead] = data;
			Serial_RxHead = next_head;
		}

		// 注释掉转发到串口2，因为串口1和串口2波特率不同（115200 vs 9600）
		// Serial2_SendByte(data);
		USART_ClearITPendingBit(USART1, USART_IT_RXNE);
	}
}

void Serial2_Init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate = 9600;  // SU03T语音模块波特率：9600
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_Init(USART2, &USART_InitStructure);

    // 恢复串口2接收中断（用于语音模块）
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);

    // 恢复USART2中断到NVIC
    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;
    NVIC_Init(&NVIC_InitStructure);

	USART_Cmd(USART2, ENABLE);
}

void Serial2_SendByte(uint8_t Byte)
{
	USART_SendData(USART2, Byte);
	while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET)
	{
	}
}

void Serial2_SendString(const char *String)
{
	while (*String != '\0')
	{
		Serial2_SendByte((uint8_t)(*String));
		String++;
	}
}

void Serial2_Printf(char *format, ...)
{
	char String[100];
	va_list arg;
	va_start(arg, format);
	vsnprintf(String, sizeof(String), format, arg);
	va_end(arg);
	Serial2_SendString(String);
}

/**
 * @brief  串口2中断服务函数
 * @note   接收SU03T语音模块发送的命令
 */
void USART2_IRQHandler(void)
{
    if (USART_GetITStatus(USART2, USART_IT_RXNE) == SET)
    {
        uint8_t data = (uint8_t)USART_ReceiveData(USART2);

        // 调用SU03T模块回调处理语音指令（关闭调试回显）
        // Serial_Printf("[USART2 RX] 0x%02X\r\n", data);
        SU03T_RxCallback(data);

        USART_ClearITPendingBit(USART2, USART_IT_RXNE);
    }
}

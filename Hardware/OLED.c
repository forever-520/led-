/**
 ******************************************************************************
 * @file    OLED.c
 * @brief   OLED显示屏驱动实现（基于IIC通信）
 * @note    使用软件模拟IIC协议与SSD1306控制器通信
 *          支持0.96寸128x64 OLED显示屏
 *          引脚连接：SCL-PB8, SDA-PB9
 ******************************************************************************
 */

#include "stm32f10x.h"
#include "OLED_Font.h"

// OLED引脚配置宏定义
#define OLED_W_SCL(x)		GPIO_WriteBit(GPIOB, GPIO_Pin_8, (BitAction)(x))   // IIC时钟线控制
#define OLED_W_SDA(x)		GPIO_WriteBit(GPIOB, GPIO_Pin_9, (BitAction)(x))   // IIC数据线控制

/**
 * @brief  OLED的IIC引脚初始化
 * @note   配置PB8(SCL)和PB9(SDA)为开漏输出模式
 *         开漏输出支持IIC的线与功能，适用于多主机通信
 */
void OLED_I2C_Init(void)
{
    // 使能GPIOB时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

	GPIO_InitTypeDef GPIO_InitStructure;
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;    // 开漏输出模式
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

	// 配置PB8为SCL时钟线
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
 	GPIO_Init(GPIOB, &GPIO_InitStructure);

	// 配置PB9为SDA数据线
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
 	GPIO_Init(GPIOB, &GPIO_InitStructure);

	// 初始化IIC总线为空闲状态（高电平）
	OLED_W_SCL(1);
	OLED_W_SDA(1);
}

/**
  * @brief  IIC通信起始信号
  * @note   在SCL为高电平时，SDA从高电平向低电平跳变
  *         起始信号标志着一次IIC通信的开始
  */
void OLED_I2C_Start(void)
{
	OLED_W_SDA(1);  // 先拉高SDA
	OLED_W_SCL(1);  // 再拉高SCL（准备起始条件）
	OLED_W_SDA(0);  // SDA下降沿（产生起始信号）
	OLED_W_SCL(0);  // 拉低SCL，准备发送数据
}

/**
  * @brief  IIC通信停止信号
  * @note   在SCL为高电平时，SDA从低电平向高电平跳变
  *         停止信号标志着一次IIC通信的结束
  */
void OLED_I2C_Stop(void)
{
	OLED_W_SDA(0);  // 先拉低SDA
	OLED_W_SCL(1);  // 再拉高SCL（准备停止条件）
	OLED_W_SDA(1);  // SDA上升沿（产生停止信号）
}

/**
  * @brief  IIC发送一个字节数据
  * @param  Byte 要发送的字节数据
  * @note   IIC协议按高位先发送，循环8次发送8位数据
  *         发送完成后产生额外一个时钟脉冲，用于接收应答信号（本驱动不处理应答）
  */
void OLED_I2C_SendByte(uint8_t Byte)
{
	uint8_t i;
	// 循环8次，发送8位数据（高位在前）
	for (i = 0; i < 8; i++)
	{
		OLED_W_SDA(Byte & (0x80 >> i));  // 从高位开始依次发送每一位
		OLED_W_SCL(1);                    // 产生时钟上升沿，数据被采样
		OLED_W_SCL(0);                    // 拉低时钟，准备下一位数据
	}
	OLED_W_SCL(1);	// 额外的一个时钟脉冲，用于从机应答（本驱动不检查应答）
	OLED_W_SCL(0);
}

/**
  * @brief  向OLED写入命令字节
  * @param  Command 要写入的命令字节
  * @note   OLED从机地址：0x78（7位地址0x3C左移1位+写标志位0）
  *         控制字节：0x00表示后续数据为命令
  */
void OLED_WriteCommand(uint8_t Command)
{
	OLED_I2C_Start();              // 发送IIC起始信号
	OLED_I2C_SendByte(0x78);       // 发送OLED从机地址（写模式）
	OLED_I2C_SendByte(0x00);       // 发送控制字节（Co=0, D/C=0，后续为命令）
	OLED_I2C_SendByte(Command);    // 发送命令字节
	OLED_I2C_Stop();               // 发送IIC停止信号
}

/**
  * @brief  向OLED写入显示数据字节
  * @param  Data 要写入的数据字节
  * @note   控制字节：0x40表示后续数据为显示数据（写入GDDRAM）
  */
void OLED_WriteData(uint8_t Data)
{
	OLED_I2C_Start();              // 发送IIC起始信号
	OLED_I2C_SendByte(0x78);       // 发送OLED从机地址（写模式）
	OLED_I2C_SendByte(0x40);       // 发送控制字节（Co=0, D/C=1，后续为数据）
	OLED_I2C_SendByte(Data);       // 发送显示数据字节
	OLED_I2C_Stop();               // 发送IIC停止信号
}

/**
  * @brief  设置OLED显示光标位置
  * @param  Y 页地址（纵坐标），范围：0~7（每页8行像素）
  * @param  X 列地址（横坐标），范围：0~127
  * @note   OLED采用页寻址模式，屏幕被分为8页，每页高8像素
  */
void OLED_SetCursor(uint8_t Y, uint8_t X)
{
	OLED_WriteCommand(0xB0 | Y);					// 设置页地址（0xB0~0xB7）
	OLED_WriteCommand(0x10 | ((X & 0xF0) >> 4));	// 设置列地址高4位
	OLED_WriteCommand(0x00 | (X & 0x0F));			// 设置列地址低4位
}

/**
  * @brief  OLED全屏清除
  * @note   将GDDRAM所有数据清零，屏幕全黑
  *         遍历8页，每页128列，共1024字节
  */
void OLED_Clear(void)
{
	uint8_t i, j;
	// 遍历8页（垂直方向）
	for (j = 0; j < 8; j++)
	{
		OLED_SetCursor(j, 0);       // 定位到该页的起始列
		// 遍历128列（水平方向）
		for(i = 0; i < 128; i++)
		{
			OLED_WriteData(0x00);   // 写入0x00清除像素
		}
	}
}

/**
  * @brief  OLED显示单个ASCII字符
  * @param  Line 行号，范围：1~4（每行占2页，高16像素）
  * @param  Column 列号，范围：1~16（每列宽8像素）
  * @param  Char 要显示的字符，范围：ASCII可见字符（' '~'~'）
  * @note   使用8x16点阵字库，字符高16像素（占2页），宽8像素
  */
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char)
{
	uint8_t i;
	// 显示字符的上半部分（第1页）
	OLED_SetCursor((Line - 1) * 2, (Column - 1) * 8);		// 设置光标到上半部分
	for (i = 0; i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i]);			// 从字库取上半部分数据
	}
	// 显示字符的下半部分（第2页）
	OLED_SetCursor((Line - 1) * 2 + 1, (Column - 1) * 8);	// 设置光标到下半部分
	for (i = 0; i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i + 8]);		// 从字库取下半部分数据
	}
}

/**
  * @brief  OLED显示字符串
  * @param  Line 起始行号，范围：1~4
  * @param  Column 起始列号，范围：1~16
  * @param  String 要显示的字符串（以'\0'结尾）
  * @note   字符串从指定位置开始横向显示，遇到'\0'停止
  */
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String)
{
	uint8_t i;
	// 遍历字符串，逐个字符显示
	for (i = 0; String[i] != '\0'; i++)
	{
		OLED_ShowChar(Line, Column + i, String[i]);  // 依次显示每个字符
	}
}

/**
  * @brief  计算整数的幂次方
  * @param  X 底数
  * @param  Y 指数
  * @return X的Y次方
  * @note   用于数字显示时的位权计算（如10的N次方）
  */
uint32_t OLED_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1;
	// 循环Y次，每次将结果乘以X
	while (Y--)
	{
		Result *= X;
	}
	return Result;
}

/**
  * @brief  OLED显示十进制无符号数字
  * @param  Line 起始行号，范围：1~4
  * @param  Column 起始列号，范围：1~16
  * @param  Number 要显示的数字，范围：0~4294967295
  * @param  Length 显示位数，范围：1~10（不足补前导0）
  * @note   从高位到低位依次提取每一位数字并显示
  */
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	// 从高位到低位逐位显示
	for (i = 0; i < Length; i++)
	{
		// 提取当前位的数字并转换为字符显示
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

/**
  * @brief  OLED显示十进制有符号数字
  * @param  Line 起始行号，范围：1~4
  * @param  Column 起始列号，范围：1~16
  * @param  Number 要显示的数字，范围：-2147483648~2147483647
  * @param  Length 显示位数（不含符号位），范围：1~10
  * @note   首位显示正负号（'+' 或 '-'），后续显示数字绝对值
  */
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length)
{
	uint8_t i;
	uint32_t Number1;

	// 判断正负并显示符号
	if (Number >= 0)
	{
		OLED_ShowChar(Line, Column, '+');  // 正数显示'+'
		Number1 = Number;
	}
	else
	{
		OLED_ShowChar(Line, Column, '-');  // 负数显示'-'
		Number1 = -Number;                 // 转换为正数处理
	}

	// 显示数字绝对值
	for (i = 0; i < Length; i++)
	{
		OLED_ShowChar(Line, Column + i + 1, Number1 / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

/**
  * @brief  OLED显示十六进制数字
  * @param  Line 起始行号，范围：1~4
  * @param  Column 起始列号，范围：1~16
  * @param  Number 要显示的数字，范围：0~0xFFFFFFFF
  * @param  Length 显示位数，范围：1~8（不足补前导0）
  * @note   0~9显示为数字字符，10~15显示为字母A~F
  */
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i, SingleNumber;
	// 从高位到低位逐位显示
	for (i = 0; i < Length; i++)
	{
		// 提取当前位的十六进制数字
		SingleNumber = Number / OLED_Pow(16, Length - i - 1) % 16;

		if (SingleNumber < 10)
		{
			// 0~9直接显示数字字符
			OLED_ShowChar(Line, Column + i, SingleNumber + '0');
		}
		else
		{
			// 10~15显示为字母A~F
			OLED_ShowChar(Line, Column + i, SingleNumber - 10 + 'A');
		}
	}
}

/**
  * @brief  OLED显示二进制数字
  * @param  Line 起始行号，范围：1~4
  * @param  Column 起始列号，范围：1~16
  * @param  Number 要显示的数字，范围：0~65535
  * @param  Length 显示位数，范围：1~16（不足补前导0）
  * @note   从高位到低位依次显示'0'或'1'
  */
void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	// 从高位到低位逐位显示
	for (i = 0; i < Length; i++)
	{
		// 提取当前位的二进制位并转换为字符显示
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(2, Length - i - 1) % 2 + '0');
	}
}

/**
  * @brief  OLED初始化函数
  * @note   按照SSD1306控制器要求的初始化序列配置OLED
  *         包括显示时钟、复用率、偏移、方向、对比度、充电泵等参数
  */
void OLED_Init(void)
{
	uint32_t i, j;

	// 上电延时，等待电源稳定
	for (i = 0; i < 1000; i++)
	{
		for (j = 0; j < 1000; j++);
	}

	OLED_I2C_Init();			// 初始化IIC通信引脚

	OLED_WriteCommand(0xAE);	// 关闭显示（初始化期间）

	OLED_WriteCommand(0xD5);	// 设置显示时钟分频比/振荡器频率
	OLED_WriteCommand(0x80);    // 分频比=1，振荡器频率默认

	OLED_WriteCommand(0xA8);	// 设置多路复用率（1到64）
	OLED_WriteCommand(0x3F);    // 64路复用（屏幕高度64像素）

	OLED_WriteCommand(0xD3);	// 设置显示偏移量
	OLED_WriteCommand(0x00);    // 无偏移

	OLED_WriteCommand(0x40);	// 设置显示开始行地址（0x40~0x7F对应0~63行）

	OLED_WriteCommand(0xA1);	// 设置段重映射：0xA1正常，0xA0左右翻转

	OLED_WriteCommand(0xC8);	// 设置COM输出扫描方向：0xC8正常，0xC0上下翻转

	OLED_WriteCommand(0xDA);	// 设置COM引脚硬件配置
	OLED_WriteCommand(0x12);    // 交替COM引脚配置

	OLED_WriteCommand(0x81);	// 设置对比度控制
	OLED_WriteCommand(0xCF);    // 对比度值（0x00~0xFF，越大越亮）

	OLED_WriteCommand(0xD9);	// 设置预充电周期
	OLED_WriteCommand(0xF1);    // Phase1=1 DCLK, Phase2=15 DCLK

	OLED_WriteCommand(0xDB);	// 设置VCOMH电压倍率
	OLED_WriteCommand(0x30);    // ~0.83 x VCC

	OLED_WriteCommand(0xA4);	// 全局显示开启：0xA4正常显示，0xA5全亮

	OLED_WriteCommand(0xA6);	// 设置显示模式：0xA6正常显示，0xA7反色显示

	OLED_WriteCommand(0x8D);	// 电荷泵设置
	OLED_WriteCommand(0x14);    // 使能内部电荷泵（0x10关闭，0x14开启）

	OLED_WriteCommand(0xAF);	// 开启显示

	OLED_Clear();				// 清屏，初始化显示内容
}

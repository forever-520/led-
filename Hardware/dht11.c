/**
 ******************************************************************************
 * @file    dht11.c
 * @brief   DHT11温湿度传感器驱动实现
 * @note    DHT11使用单总线协议，通过一个GPIO引脚完成双向通信
 *          数据格式：湿度整数+湿度小数+温度整数+温度小数+校验和（共5字节）
 ******************************************************************************
 */

#include "dht11.h"
#include "stm32f10x.h"
#include "Delay.h"

// DHT11 数据引脚定义（使用PB0引脚）
#define DHT11_GPIO_PORT GPIOB
#define DHT11_GPIO_PIN  GPIO_Pin_0

// 引脚模式快速切换宏（直接操作寄存器）
#define DHT11_IO_OUT()  {GPIOB->CRL &= 0xFFFFFFF0; GPIOB->CRL |= 0x00000003;}  // 推挽输出模式
#define DHT11_IO_IN()   {GPIOB->CRL &= 0xFFFFFFF0; GPIOB->CRL |= 0x00000008;}  // 上拉输入模式

// 引脚电平操作宏
#define DHT11_DQ_OUT_HIGH GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)       // 输出高电平
#define DHT11_DQ_OUT_LOW  GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)     // 输出低电平
#define DHT11_DQ_IN       GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN)  // 读取输入电平

/**
 * @brief  初始化DHT11传感器
 * @note   配置GPIO引脚为推挽输出模式，默认输出高电平（空闲状态）
 */
void DHT11_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    // 使能 GPIOB 时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    // 配置 PB0 为推挽输出，速度50MHz
    GPIO_InitStructure.GPIO_Pin = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);

    // 默认输出高电平（单总线空闲状态为高电平）
    DHT11_DQ_OUT_HIGH;
}

/**
 * @brief  向DHT11发送起始信号
 * @note   主机拉低数据线至少18ms，然后拉高20-40us，通知DHT11准备发送数据
 */
static void DHT11_Start(void)
{
    DHT11_IO_OUT();        // 设置为输出模式
    DHT11_DQ_OUT_LOW;      // 拉低数据线（起始信号）
    Delay_ms(20);          // 保持低电平至少18ms（这里延时20ms）
    DHT11_DQ_OUT_HIGH;     // 拉高数据线
    Delay_us(30);          // 等待DHT11响应（20-40us）
}

/**
 * @brief  等待DHT11的响应信号
 * @return 0：DHT11响应成功；1：DHT11无响应（超时）
 * @note   DHT11响应过程：先拉低80us，再拉高80us
 */
static uint8_t DHT11_Check(void)
{
    uint8_t retry = 0;

    DHT11_IO_IN();  // 设置为输入模式，准备接收DHT11的响应

    // 第一步：等待DHT11拉低数据线（响应信号的第一阶段，持续80us）
    while(DHT11_DQ_IN && retry < 100)  // 如果数据线一直为高，说明无响应
    {
        retry++;
        Delay_us(1);
    }
    if(retry >= 100) return 1;  // 超时，DHT11无响应

    retry = 0;
    // 第二步：等待DHT11拉高数据线（响应信号的第二阶段，持续80us）
    while(!DHT11_DQ_IN && retry < 100)  // 等待数据线变为高电平
    {
        retry++;
        Delay_us(1);
    }
    if(retry >= 100) return 1;  // 超时，DHT11响应异常

    return 0;  // 响应成功
}

/**
 * @brief  从DHT11读取一个位（bit）
 * @return 0或1（数据位的值）
 * @note   DHT11数据位编码规则：
 *         - 数据0：50us低电平 + 26-28us高电平
 *         - 数据1：50us低电平 + 70us高电平
 *         通过检测高电平持续时间来判断是0还是1
 */
static uint8_t DHT11_Read_Bit(void)
{
    uint8_t retry = 0;

    // 第一步：等待低电平结束（每个数据位开始时都有50us低电平）
    while(DHT11_DQ_IN && retry < 100)
    {
        retry++;
        Delay_us(1);
    }

    retry = 0;
    // 第二步：等待高电平开始
    while(!DHT11_DQ_IN && retry < 100)
    {
        retry++;
        Delay_us(1);
    }

    // 第三步：延时40us后检测电平状态
    // 如果是数据0（高电平26-28us），此时应该已经变为低电平
    // 如果是数据1（高电平70us），此时仍然是高电平
    Delay_us(40);

    if(DHT11_DQ_IN) return 1;  // 高电平持续时间长，表示数据位1
    else return 0;              // 高电平持续时间短，表示数据位0
}

/**
 * @brief  从DHT11读取一个字节（8位数据）
 * @return 读取到的字节数据
 * @note   高位在前，依次读取8个位并组合成一个字节
 */
static uint8_t DHT11_Read_Byte(void)
{
    uint8_t i, data = 0;

    // 循环读取8个位
    for(i = 0; i < 8; i++)
    {
        data <<= 1;                  // 数据左移1位，为新读取的位腾出空间
        data |= DHT11_Read_Bit();    // 读取1位数据并存入最低位
    }

    return data;  // 返回组合后的字节
}

/**
 * @brief  读取DHT11的温湿度数据
 * @param  temperature：用于存储温度值的指针（单位：摄氏度）
 * @param  humidity：用于存储湿度值的指针（单位：%RH）
 * @return 0：读取成功；1：读取失败（无响应或校验错误）
 * @note   DHT11数据格式（5字节共40位）：
 *         buf[0]：湿度整数部分
 *         buf[1]：湿度小数部分（DHT11固定为0）
 *         buf[2]：温度整数部分
 *         buf[3]：温度小数部分（DHT11固定为0）
 *         buf[4]：校验和 = buf[0] + buf[1] + buf[2] + buf[3]
 *         如果读取失败，temperature和humidity保持上次有效值不变
 */
uint8_t DHT11_Read_Data(uint8_t *temperature, uint8_t *humidity)
{
    uint8_t buf[5] = {0};  // 存储5字节数据，初始化为0
    uint8_t i;

    // 第一步：发送起始信号
    DHT11_Start();

    // 第二步：检查DHT11是否响应
    if(DHT11_Check() == 0)
    {
        // 第三步：读取40位数据（5个字节）
        for(i = 0; i < 5; i++)
        {
            buf[i] = DHT11_Read_Byte();
        }

        // 第四步：校验数据（校验和 = 前4字节之和）
        if((buf[0] + buf[1] + buf[2] + buf[3]) == buf[4])
        {
            // 额外校验：湿度和温度应该在合理范围内
            if(buf[0] <= 100 && buf[2] <= 60)  // 湿度0-100%，温度0-60℃
            {
                *humidity = buf[0];       // 湿度整数部分
                *temperature = buf[2];    // 温度整数部分
                return 0;  // 读取成功
            }
        }
    }

    return 1;  // 读取失败（无响应或校验错误）
}


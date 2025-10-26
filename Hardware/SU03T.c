/**
 ******************************************************************************
 * @file    SU03T.c
 * @brief   SU03T语音识别模块驱动实现
 * @note    使用环形缓冲区接收语音命令
 ******************************************************************************
 */

#include "SU03T.h"

// ============================================================================
// 私有变量
// ============================================================================

// 接收缓冲区（环形缓冲）
static volatile uint8_t SU03T_RxBuffer[SU03T_RX_BUFFER_SIZE];
static volatile uint16_t SU03T_RxHead = 0;  // 写指针
static volatile uint16_t SU03T_RxTail = 0;  // 读指针

// ============================================================================
// 函数实现
// ============================================================================

/**
 * @brief  SU03T模块初始化
 */
void SU03T_Init(void)
{
    // 清空缓冲区
    SU03T_RxHead = 0;
    SU03T_RxTail = 0;

    // 注意：串口2硬件初始化由Serial2_Init()完成
    // 中断配置在Serial.c中统一管理
}

/**
 * @brief  检查是否有新的语音命令
 * @return 1=有新命令，0=无新命令
 */
uint8_t SU03T_HasCommand(void)
{
    return (SU03T_RxHead != SU03T_RxTail) ? 1 : 0;
}

/**
 * @brief  获取语音命令数据
 * @return 语音命令字节，无数据时返回0
 */
uint8_t SU03T_GetCommand(void)
{
    if (SU03T_RxHead == SU03T_RxTail)
    {
        return 0;  // 缓冲区空
    }

    // 从缓冲区读取数据
    uint8_t data = SU03T_RxBuffer[SU03T_RxTail];
    SU03T_RxTail = (SU03T_RxTail + 1) % SU03T_RX_BUFFER_SIZE;

    return data;
}

/**
 * @brief  串口2接收中断回调函数
 * @param  data: 接收到的字节
 * @note   由USART2_IRQHandler调用
 */
void SU03T_RxCallback(uint8_t data)
{
    // 检查是否为有效的语音命令
    uint8_t is_valid = 0;

    if ((data >= 0x11 && data <= 0x19) ||  // 0x11-0x19
        data == 0x20 ||                      // 护眼模式
        data == 0x22)                        // 休闲模式
    {
        is_valid = 1;
    }

    if (is_valid)
    {
        uint16_t next_head = (SU03T_RxHead + 1) % SU03T_RX_BUFFER_SIZE;

        // 检查缓冲区是否满
        if (next_head != SU03T_RxTail)
        {
            SU03T_RxBuffer[SU03T_RxHead] = data;
            SU03T_RxHead = next_head;
        }
        // 如果缓冲区满，丢弃新数据（也可以选择覆盖最旧数据）
    }
}

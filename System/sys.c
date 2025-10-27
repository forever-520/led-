/**
 ******************************************************************************
 * @file    sys.c
 * @brief   STM32系统底层功能模块实现
 * @note    包含中断控制、栈指针设置、低功耗等底层功能
 ******************************************************************************
 */

#include "sys.h"

/**
 * @brief  进入待机模式（WFI指令）
 * @note   执行WFI（Wait For Interrupt）指令，使CPU进入低功耗等待中断状态
 *         当有中断发生时，CPU会自动唤醒
 * @retval 无
 */
void WFI_SET(void)
{
	__ASM volatile("wfi");  // 执行WFI汇编指令，CPU进入睡眠状态等待中断
}

/**
 * @brief  关闭所有中断
 * @note   执行CPSID I指令，禁止所有可屏蔽中断（除了NMI和HardFault）
 *         用于进入临界区，保护重要代码段不被中断打断
 * @retval 无
 */
void INTX_DISABLE(void)
{
	__ASM volatile("cpsid i");  // 关闭所有中断
}

/**
 * @brief  开启所有中断
 * @note   执行CPSIE I指令，使能所有可屏蔽中断
 *         用于退出临界区，恢复中断响应
 * @retval 无
 */
void INTX_ENABLE(void)
{
	__ASM volatile("cpsie i");  // 开启所有中断
}

/**
 * @brief  设置栈顶地址
 * @param  addr: 栈顶地址
 * @note   用于修改主栈指针MSP（Main Stack Pointer）的值
 *         通常用于系统启动或者跳转到其他程序时初始化栈
 * @retval 无
 */
__asm void MSR_MSP(u32 addr)
{
    MSR MSP, r0     // 将r0寄存器的值（addr参数）写入主栈指针MSP
    BX r14          // 返回，r14寄存器保存返回地址
}

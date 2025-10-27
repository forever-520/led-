/**
 ******************************************************************************
 * @file    sys.h
 * @brief   STM32系统底层配置头文件
 * @note    提供位带操作、GPIO快速访问宏定义和底层汇编函数
 ******************************************************************************
 */

#ifndef __SYS_H
#define __SYS_H
#include "stm32f10x.h"

// ============================================================================
// 系统配置
// ============================================================================

/**
 * @brief  操作系统支持配置
 * @note   0: 不支持UCOS
 *         1: 支持UCOS
 */
#define SYSTEM_SUPPORT_OS		0		// 定义系统文件夹是否支持UCOS

// ============================================================================
// 位带操作宏定义（实现51单片机类似的GPIO控制功能）
// ============================================================================

/**
 * @brief  位带地址转换宏
 * @param  addr: 外设地址
 * @param  bitnum: 位编号(0-31)
 * @note   实现思想参考《CM3权威指南》第五章(87页~92页)
 *         将对位的操作转换为对地址的操作
 */
#define BITBAND(addr, bitnum) ((addr & 0xF0000000)+0x2000000+((addr &0xFFFFF)<<5)+(bitnum<<2))

/**
 * @brief  访问内存地址宏
 * @param  addr: 内存地址
 */
#define MEM_ADDR(addr)  *((volatile unsigned long  *)(addr))

/**
 * @brief  位带操作宏
 * @param  addr: 外设地址
 * @param  bitnum: 位编号
 * @note   可以像51单片机一样对GPIO进行位操作
 */
#define BIT_ADDR(addr, bitnum)   MEM_ADDR(BITBAND(addr, bitnum))

// ============================================================================
// GPIO寄存器地址映射（输出数据寄存器ODR）
// ============================================================================

#define GPIOA_ODR_Addr    (GPIOA_BASE+12) // 0x4001080C - GPIOA输出数据寄存器地址
#define GPIOB_ODR_Addr    (GPIOB_BASE+12) // 0x40010C0C - GPIOB输出数据寄存器地址
#define GPIOC_ODR_Addr    (GPIOC_BASE+12) // 0x4001100C - GPIOC输出数据寄存器地址
#define GPIOD_ODR_Addr    (GPIOD_BASE+12) // 0x4001140C - GPIOD输出数据寄存器地址
#define GPIOE_ODR_Addr    (GPIOE_BASE+12) // 0x4001180C - GPIOE输出数据寄存器地址
#define GPIOF_ODR_Addr    (GPIOF_BASE+12) // 0x40011A0C - GPIOF输出数据寄存器地址
#define GPIOG_ODR_Addr    (GPIOG_BASE+12) // 0x40011E0C - GPIOG输出数据寄存器地址

// ============================================================================
// GPIO寄存器地址映射（输入数据寄存器IDR）
// ============================================================================

#define GPIOA_IDR_Addr    (GPIOA_BASE+8) // 0x40010808 - GPIOA输入数据寄存器地址
#define GPIOB_IDR_Addr    (GPIOB_BASE+8) // 0x40010C08 - GPIOB输入数据寄存器地址
#define GPIOC_IDR_Addr    (GPIOC_BASE+8) // 0x40011008 - GPIOC输入数据寄存器地址
#define GPIOD_IDR_Addr    (GPIOD_BASE+8) // 0x40011408 - GPIOD输入数据寄存器地址
#define GPIOE_IDR_Addr    (GPIOE_BASE+8) // 0x40011808 - GPIOE输入数据寄存器地址
#define GPIOF_IDR_Addr    (GPIOF_BASE+8) // 0x40011A08 - GPIOF输入数据寄存器地址
#define GPIOG_IDR_Addr    (GPIOG_BASE+8) // 0x40011E08 - GPIOG输入数据寄存器地址

// ============================================================================
// GPIO快速操作宏（仅对单一IO口操作，确保n的值小于16）
// ============================================================================

/**
 * @brief  GPIOA端口输出控制
 * @param  n: 引脚编号(0-15)
 * @note   使用示例: PAout(5) = 1;  // 设置PA5输出高电平
 */
#define PAout(n)   BIT_ADDR(GPIOA_ODR_Addr,n)

/**
 * @brief  GPIOA端口输入读取
 * @param  n: 引脚编号(0-15)
 * @note   使用示例: if(PAin(5)) {...}  // 读取PA5输入状态
 */
#define PAin(n)    BIT_ADDR(GPIOA_IDR_Addr,n)

/**
 * @brief  GPIOB端口输出控制
 * @param  n: 引脚编号(0-15)
 */
#define PBout(n)   BIT_ADDR(GPIOB_ODR_Addr,n)

/**
 * @brief  GPIOB端口输入读取
 * @param  n: 引脚编号(0-15)
 */
#define PBin(n)    BIT_ADDR(GPIOB_IDR_Addr,n)

/**
 * @brief  GPIOC端口输出控制
 * @param  n: 引脚编号(0-15)
 */
#define PCout(n)   BIT_ADDR(GPIOC_ODR_Addr,n)

/**
 * @brief  GPIOC端口输入读取
 * @param  n: 引脚编号(0-15)
 */
#define PCin(n)    BIT_ADDR(GPIOC_IDR_Addr,n)

/**
 * @brief  GPIOD端口输出控制
 * @param  n: 引脚编号(0-15)
 */
#define PDout(n)   BIT_ADDR(GPIOD_ODR_Addr,n)

/**
 * @brief  GPIOD端口输入读取
 * @param  n: 引脚编号(0-15)
 */
#define PDin(n)    BIT_ADDR(GPIOD_IDR_Addr,n)

/**
 * @brief  GPIOE端口输出控制
 * @param  n: 引脚编号(0-15)
 */
#define PEout(n)   BIT_ADDR(GPIOE_ODR_Addr,n)

/**
 * @brief  GPIOE端口输入读取
 * @param  n: 引脚编号(0-15)
 */
#define PEin(n)    BIT_ADDR(GPIOE_IDR_Addr,n)

/**
 * @brief  GPIOF端口输出控制
 * @param  n: 引脚编号(0-15)
 */
#define PFout(n)   BIT_ADDR(GPIOF_ODR_Addr,n)

/**
 * @brief  GPIOF端口输入读取
 * @param  n: 引脚编号(0-15)
 */
#define PFin(n)    BIT_ADDR(GPIOF_IDR_Addr,n)

/**
 * @brief  GPIOG端口输出控制
 * @param  n: 引脚编号(0-15)
 */
#define PGout(n)   BIT_ADDR(GPIOG_ODR_Addr,n)

/**
 * @brief  GPIOG端口输入读取
 * @param  n: 引脚编号(0-15)
 */
#define PGin(n)    BIT_ADDR(GPIOG_IDR_Addr,n)

// ============================================================================
// 底层汇编函数声明
// ============================================================================

/**
 * @brief  执行WFI指令（等待中断）
 * @note   使处理器进入睡眠模式，等待中断唤醒，用于降低功耗
 */
void WFI_SET(void);

/**
 * @brief  关闭所有中断
 * @note   设置PRIMASK寄存器，禁止所有可屏蔽中断
 */
void INTX_DISABLE(void);

/**
 * @brief  开启所有中断
 * @note   清除PRIMASK寄存器，使能所有可屏蔽中断
 */
void INTX_ENABLE(void);

/**
 * @brief  设置主堆栈指针MSP
 * @param  addr: 堆栈地址
 * @note   用于系统初始化时设置堆栈起始地址
 */
void MSR_MSP(u32 addr);

#endif

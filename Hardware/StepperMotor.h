/**
 ******************************************************************************
 * @file    StepperMotor.h
 * @brief   28BYJ-48步进电机驱动头文件（配合ULN2003驱动板使用）
 * @note    硬件连接：
 *          IN1 -> PB12  (ULN2003驱动板输入1)
 *          IN2 -> PB13  (ULN2003驱动板输入2)
 *          IN3 -> PB14  (ULN2003驱动板输入3)
 *          IN4 -> PB15  (ULN2003驱动板输入4)
 *
 *          电机参数：
 *          - 步进角：5.625°/64（减速比1:64）
 *          - 一圈步数：4096步（64*64=4096，因为内部是8步）
 *          - 工作电压：5V
 *          - 驱动方式：四相八拍（最平滑）
 *
 *          ULN2003驱动板说明：
 *          - ULN2003是达林顿晶体管阵列芯片
 *          - 作用：放大STM32的GPIO输出电流（20mA->200mA）
 *          - 28BYJ-48电机线圈需要较大电流，STM32无法直接驱动
 *          - 驱动板上有LED指示灯，方便调试
 ******************************************************************************
 */

#ifndef __STEPPERMOTOR_H
#define __STEPPERMOTOR_H

#include "stm32f10x.h"

// 引脚定义（可根据实际硬件修改）
#define STEPPER_GPIO_PORT    GPIOB
#define STEPPER_GPIO_CLK     RCC_APB2Periph_GPIOB
#define STEPPER_PIN_IN1      GPIO_Pin_12
#define STEPPER_PIN_IN2      GPIO_Pin_13
#define STEPPER_PIN_IN3      GPIO_Pin_14
#define STEPPER_PIN_IN4      GPIO_Pin_15

// 电机参数
#define STEPS_PER_REVOLUTION 4096  // 一圈所需步数（减速比后）

// 旋转方向
typedef enum
{
    STEPPER_DIR_CW  = 0,  // 顺时针（Clockwise）
    STEPPER_DIR_CCW = 1   // 逆时针（Counter-Clockwise）
} StepperMotor_Direction;

// 函数声明

/**
 * @brief  初始化步进电机GPIO引脚
 * @param  无
 * @retval 无
 */
void StepperMotor_Init(void);

/**
 * @brief  步进电机旋转指定步数
 * @param  steps: 要旋转的步数（正数顺时针，负数逆时针）
 * @param  speed_delay_ms: 每步之间的延时（ms），控制速度（建议2-10ms）
 * @retval 无
 * @note   例：StepperMotor_Rotate(4096, 2) 表示顺时针旋转一圈，速度较快
 */
void StepperMotor_Rotate(int32_t steps, uint16_t speed_delay_ms);

/**
 * @brief  步进电机旋转指定角度
 * @param  angle: 要旋转的角度（正数顺时针，负数逆时针）
 * @param  speed_delay_ms: 每步之间的延时（ms），控制速度
 * @retval 无
 * @note   例：StepperMotor_RotateAngle(90, 3) 表示顺时针旋转90度
 */
void StepperMotor_RotateAngle(int16_t angle, uint16_t speed_delay_ms);

/**
 * @brief  步进电机停止（所有线圈断电）
 * @param  无
 * @retval 无
 * @note   断电后电机无保持力矩，可手动旋转
 */
void StepperMotor_Stop(void);

#endif /* __STEPPERMOTOR_H */

/**
 ******************************************************************************
 * @file    StepperMotor.c
 * @brief   28BYJ-48步进电机驱动实现文件（配合ULN2003驱动板使用）
 * @note    驱动原理：
 *          28BYJ-48是四相减速步进电机，通过ULN2003驱动板控制
 *          采用四相八拍方式驱动，顺序如下：
 *
 *          步骤  IN1  IN2  IN3  IN4  说明
 *          --------------------------------
 *           0    1    0    0    0   A相通电
 *           1    1    1    0    0   A、B相通电
 *           2    0    1    0    0   B相通电
 *           3    0    1    1    0   B、C相通电
 *           4    0    0    1    0   C相通电
 *           5    0    0    1    1   C、D相通电
 *           6    0    0    0    1   D相通电
 *           7    1    0    0    1   D、A相通电
 *
 *          八拍方式特点：
 *          - 转矩大：相邻线圈同时通电，磁场强
 *          - 噪音小：过渡平滑
 *          - 步进角小：精度高（5.625°/64）
 *          - 功耗适中：每次两相或一相通电
 *
 *          ULN2003工作原理：
 *          - STM32输出高电平 -> ULN2003导通 -> 线圈通电
 *          - STM32输出低电平 -> ULN2003截止 -> 线圈断电
 ******************************************************************************
 */

#include "StepperMotor.h"
#include "Delay.h"

// 四相八拍步进表（对应IN1、IN2、IN3、IN4的状态）
// 每个字节的低4位分别对应4个输入引脚
// bit0=IN1, bit1=IN2, bit2=IN3, bit3=IN4
static const uint8_t StepSequence[8] = {
    0x01,  // 0001 - 只有IN1通电（A相）
    0x03,  // 0011 - IN1和IN2通电（A、B相）
    0x02,  // 0010 - 只有IN2通电（B相）
    0x06,  // 0110 - IN2和IN3通电（B、C相）
    0x04,  // 0100 - 只有IN3通电（C相）
    0x0C,  // 1100 - IN3和IN4通电（C、D相）
    0x08,  // 1000 - 只有IN4通电（D相）
    0x09   // 1001 - IN4和IN1通电（D、A相）
};

/**
 * @brief  初始化步进电机GPIO引脚
 * @param  无
 * @retval 无
 */
void StepperMotor_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    // 使能GPIOB时钟
    RCC_APB2PeriphClockCmd(STEPPER_GPIO_CLK, ENABLE);

    // 配置GPIO为推挽输出，50MHz
    GPIO_InitStructure.GPIO_Pin = STEPPER_PIN_IN1 | STEPPER_PIN_IN2 |
                                   STEPPER_PIN_IN3 | STEPPER_PIN_IN4;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;  // 推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(STEPPER_GPIO_PORT, &GPIO_InitStructure);

    // 初始化所有引脚为低电平（电机停止）
    StepperMotor_Stop();
}

/**
 * @brief  内部函数：设置步进电机某一步的状态
 * @param  step: 步进表索引（0-7）
 * @retval 无
 */
static void StepperMotor_SetStep(uint8_t step)
{
    uint8_t pattern;

    // 获取当前步的位模式（步进表索引对8取模，确保在0-7范围内）
    pattern = StepSequence[step % 8];

    // 根据位模式设置各引脚电平
    // 位0对应IN1，位1对应IN2，位2对应IN3，位3对应IN4
    if (pattern & 0x01)  // 检查bit0
        GPIO_SetBits(STEPPER_GPIO_PORT, STEPPER_PIN_IN1);
    else
        GPIO_ResetBits(STEPPER_GPIO_PORT, STEPPER_PIN_IN1);

    if (pattern & 0x02)  // 检查bit1
        GPIO_SetBits(STEPPER_GPIO_PORT, STEPPER_PIN_IN2);
    else
        GPIO_ResetBits(STEPPER_GPIO_PORT, STEPPER_PIN_IN2);

    if (pattern & 0x04)  // 检查bit2
        GPIO_SetBits(STEPPER_GPIO_PORT, STEPPER_PIN_IN3);
    else
        GPIO_ResetBits(STEPPER_GPIO_PORT, STEPPER_PIN_IN3);

    if (pattern & 0x08)  // 检查bit3
        GPIO_SetBits(STEPPER_GPIO_PORT, STEPPER_PIN_IN4);
    else
        GPIO_ResetBits(STEPPER_GPIO_PORT, STEPPER_PIN_IN4);
}

/**
 * @brief  步进电机旋转指定步数
 * @param  steps: 要旋转的步数（正数顺时针，负数逆时针）
 * @param  speed_delay_ms: 每步之间的延时（ms），控制速度（建议2-10ms）
 * @retval 无
 * @note   使用示例：
 *         StepperMotor_Rotate(4096, 2);  // 顺时针旋转一圈，速度快
 *         StepperMotor_Rotate(-2048, 5); // 逆时针旋转半圈，速度慢
 */
void StepperMotor_Rotate(int32_t steps, uint16_t speed_delay_ms)
{
    int32_t i;
    uint8_t step_index = 0;
    StepperMotor_Direction direction;

    // 确定旋转方向和实际步数
    if (steps >= 0)
    {
        direction = STEPPER_DIR_CW;  // 顺时针
    }
    else
    {
        direction = STEPPER_DIR_CCW;  // 逆时针
        steps = -steps;  // 转换为正数
    }

    // 执行步进
    for (i = 0; i < steps; i++)
    {
        // 设置当前步
        StepperMotor_SetStep(step_index);

        // 延时控制速度
        // 延时越短，速度越快；延时越长，速度越慢
        Delay_ms(speed_delay_ms);

        // 更新步进索引
        if (direction == STEPPER_DIR_CW)
        {
            // 顺时针：索引递增（0->1->2->...->7->0）
            step_index++;
            if (step_index >= 8)
                step_index = 0;
        }
        else
        {
            // 逆时针：索引递减（0->7->6->...->1->0）
            if (step_index == 0)
                step_index = 7;
            else
                step_index--;
        }
    }

    // 旋转完成后停止（可选，如需保持力矩可注释此行）
    StepperMotor_Stop();
}

/**
 * @brief  步进电机旋转指定角度
 * @param  angle: 要旋转的角度（正数顺时针，负数逆时针）
 * @param  speed_delay_ms: 每步之间的延时（ms），控制速度
 * @retval 无
 * @note   使用示例：
 *         StepperMotor_RotateAngle(90, 3);   // 顺时针旋转90度
 *         StepperMotor_RotateAngle(-180, 5); // 逆时针旋转180度
 *         StepperMotor_RotateAngle(360, 2);  // 顺时针旋转一圈
 */
void StepperMotor_RotateAngle(int16_t angle, uint16_t speed_delay_ms)
{
    int32_t steps;

    // 计算角度对应的步数
    // 公式：步数 = (角度 / 360) * 每圈步数
    // 使用长整型避免溢出
    steps = ((int32_t)angle * STEPS_PER_REVOLUTION) / 360;

    // 调用步进函数
    StepperMotor_Rotate(steps, speed_delay_ms);
}

/**
 * @brief  步进电机停止（所有线圈断电）
 * @param  无
 * @retval 无
 * @note   断电后电机无保持力矩，可手动旋转
 *         如果需要保持位置，可以不调用此函数，保持最后一步的线圈通电状态
 */
void StepperMotor_Stop(void)
{
    // 所有引脚设置为低电平，ULN2003截止，线圈断电
    GPIO_ResetBits(STEPPER_GPIO_PORT, STEPPER_PIN_IN1);
    GPIO_ResetBits(STEPPER_GPIO_PORT, STEPPER_PIN_IN2);
    GPIO_ResetBits(STEPPER_GPIO_PORT, STEPPER_PIN_IN3);
    GPIO_ResetBits(STEPPER_GPIO_PORT, STEPPER_PIN_IN4);
}

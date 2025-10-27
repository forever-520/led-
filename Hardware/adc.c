/* =============================================================================
 * 模块名称  : adc.c（ADC 模拟采集驱动）
 * 模块职责  : 提供 ADC1 初始化、单次采样以及多次平均采样接口
 * 应用场景  : 智能灯光系统中读取环境光、温湿度等模拟信号
 * 依赖说明  : 依赖 stm32f10x 标准外设库与 Delay 延时模块
 * 编码约定  : 文件使用 UTF-8 编码，确保编译环境支持中文显示
 * =============================================================================
 */
#include "adc.h"        // 引入 ADC 模块头文件，获取类型定义与函数声明
#include "Delay.h"      // 引入延时模块头文件，提供 Delay_ms 函数
// -----------------------------------------------------------------------------
void Adc_Init(void)     // 函数：完成 ADC1 的初始化配置
{ // 函数体开始
    ADC_InitTypeDef ADC_InitStructure;       // 定义 ADC 初始化结构体变量
    GPIO_InitTypeDef GPIO_InitStructure;     // 定义 GPIO 初始化结构体变量
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_ADC1, ENABLE); // 使能 GPIOA 与 ADC1 外设时钟
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);        // 将 ADC 工作时钟分频至 PCLK2/6（72MHz -> 12MHz）
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;        // 选择 PA1 作为模拟输入引脚
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;    // 将 PA1 配置为模拟输入模式
    GPIO_Init(GPIOA, &GPIO_InitStructure);           // 应用 GPIO 配置到端口 A
    ADC_DeInit(ADC1);                        // 复位 ADC1 以清除历史配置
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;              // 设置 ADC 独立工作模式
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;                   // 关闭扫描模式（仅采样单通道）
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;             // 关闭连续转换模式（按需采样）
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None; // 设定由软件触发转换
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;          // 设置转换结果右对齐
    ADC_InitStructure.ADC_NbrOfChannel = 1;                         // 设定规则组序列长度为 1
    ADC_Init(ADC1, &ADC_InitStructure);                             // 将配置写入 ADC1 寄存器
    ADC_Cmd(ADC1, ENABLE);                  // 使能 ADC1 外设
    ADC_ResetCalibration(ADC1);             // 启动复位校准流程
    while (ADC_GetResetCalibrationStatus(ADC1))      // 轮询等待复位校准完成
    { // 循环等待复位校准结束
    } // 循环结束
    ADC_StartCalibration(ADC1);             // 启动正式校准流程
    while (ADC_GetCalibrationStatus(ADC1))           // 轮询等待正式校准完成
    { // 循环等待正式校准结束
    } // 循环结束
    // ADC_SoftwareStartConvCmd(ADC1, ENABLE); // 预留代码：如需连续转换可取消注释
} // 函数体结束
// -----------------------------------------------------------------------------
u16 Get_Adc(u8 ch) // 函数：读取指定通道的一次 ADC 原始值
{ // 函数体开始
    ADC_RegularChannelConfig(ADC1, ch, 1, ADC_SampleTime_239Cycles5); // 配置指定通道为规则组第 1 个采样，设置长采样时间
    ADC_SoftwareStartConvCmd(ADC1, ENABLE); // 通过软件指令启动一次转换
    while (!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC))   // 轮询等待转换完成标志
    { // 循环等待转换结束
    } // 循环结束
    return ADC_GetConversionValue(ADC1);   // 返回 ADC1 最近一次转换结果
} // 函数体结束
// -----------------------------------------------------------------------------
u16 Get_Adc_Average(u8 ch, u8 times) // 函数：多次采样取平均值以提高稳定性
{ // 函数体开始
    u32 temp_val = 0;             // 定义 32 位累加变量用于求和
    u8 t;                         // 定义循环计数变量
    for (t = 0; t < times; t++)   // 循环执行指定次数的采样
    { // 循环体开始
        temp_val += Get_Adc(ch);  // 调用单次采样函数并累加结果
        Delay_ms(5);              // 每次采样间隔 5ms 以等待信号稳定
    } // 循环体结束
    return (u16)(temp_val / times); // 计算平均值并转换为 16 位结果
} // 函数体结束

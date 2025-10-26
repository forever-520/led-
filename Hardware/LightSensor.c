/**
 ******************************************************************************
 * @file    LightSensor.c
 * @brief   光敏电阻传感器驱动实现
 * @note    使用ADC1_CH1（PA1）读取光强度
 *          光敏电阻阻值随光强增加而减小
 ******************************************************************************
 */

#include "LightSensor.h"
#include "Delay.h"

/**
 * @brief  初始化光敏电阻传感器
 * @note   使用ADC1_CH1（PA1）读取光强度
 */
void LightSensor_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	ADC_InitTypeDef ADC_InitStructure;

	// 1. 使能时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_ADC1, ENABLE);

	// 2. 设置ADC分频因子：72M/6=12M，ADC最大时钟不能超过14M
	RCC_ADCCLKConfig(RCC_PCLK2_Div6);

	// 3. 配置PA1为模拟输入
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;  // 模拟输入
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	// 4. 复位ADC1
	ADC_DeInit(ADC1);

	// 5. 配置ADC1
	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;              // 独立模式
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;                   // 单通道模式
	ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;             // 单次转换模式
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None; // 软件触发
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;          // 数据右对齐
	ADC_InitStructure.ADC_NbrOfChannel = 1;                         // 1个通道
	ADC_Init(ADC1, &ADC_InitStructure);

	// 6. 使能ADC1
	ADC_Cmd(ADC1, ENABLE);

	// 7. 复位校准
	ADC_ResetCalibration(ADC1);
	while(ADC_GetResetCalibrationStatus(ADC1)); // 等待复位校准完成

	// 8. 开始校准
	ADC_StartCalibration(ADC1);
	while(ADC_GetCalibrationStatus(ADC1)); // 等待校准完成
}

/**
 * @brief  读取单次ADC值
 * @param  ch：ADC通道号
 * @return ADC转换值（0-4095）
 */
static uint16_t LightSensor_GetADC(uint8_t ch)
{
	// 配置ADC通道、序列和采样时间
	ADC_RegularChannelConfig(ADC1, ch, 1, ADC_SampleTime_239Cycles5);

	// 启动软件转换
	ADC_SoftwareStartConvCmd(ADC1, ENABLE);

	// 等待转换完成
	while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC));

	// 返回转换结果
	return ADC_GetConversionValue(ADC1);
}

/**
 * @brief  读取多次ADC平均值
 * @param  ch：ADC通道号
 * @param  times：采样次数
 * @return ADC平均值（0-4095）
 */
static uint16_t LightSensor_GetADCAverage(uint8_t ch, uint8_t times)
{
	uint32_t sum = 0;
	uint8_t i;

	for(i = 0; i < times; i++)
	{
		sum += LightSensor_GetADC(ch);
		Delay_ms(5);
	}

	return sum / times;
}

/**
 * @brief  读取光强度ADC原始值
 * @return ADC值（0-4095）
 * @note   值越大表示光强越强
 */
uint16_t LightSensor_ReadRaw(void)
{
	// 读取PA1（ADC1_CH1）的平均值（采样10次）
	return LightSensor_GetADCAverage(ADC_Channel_1, 10);
}

/**
 * @brief  读取光强度百分比
 * @return 光强百分比（0-100%）
 * @note   0%表示完全黑暗，100%表示最强光
 *         光敏电阻特性：光强增加时阻值减小，ADC值减小
 *         因此需要反转：100% - 原值
 */
uint8_t LightSensor_ReadPercent(void)
{
	uint16_t adc_value;

	// 读取ADC值
	adc_value = LightSensor_ReadRaw();

	// 反转转换为百分比（ADC值越小，光强越大）
	// 4095 -> 0%（暗），0 -> 100%（亮）
	return (uint8_t)(100 - ((adc_value * 100) / 4095));
}

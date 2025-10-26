/**
 ******************************************************************************
 * @file    main.c
 * @brief   智能灯光系统主程序（重构版）
 * @note    集成三种模式：Manual/Auto/Remote
 *          支持定时器、云平台通信、OLED显示
 ******************************************************************************
 */

#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"
#include "Key.h"
#include "LED.h"
#include "DHT11.h"
#include "Photoresistor.h"
#include "HC-SR501.h"
#include "Relay.h"
#include "StepperMotor.h"
#include "esp8266.h"

// System模块
#include "SystemMode.h"
#include "UI.h"
#include "KeyHandler.h"
#include "AutoControl.h"
#include "TimerControl.h"
#include "CloudControl.h"

// 定时器标志
volatile uint8_t second_flag = 0;      // 1秒标志
volatile uint8_t key_scan_flag = 0;    // 20ms按键扫描标志
volatile uint8_t ui_update_flag = 0;   // 100ms界面刷新标志

/**
 * @brief  TIM2中断服务函数（1ms定时器）
 */
void TIM2_IRQHandler(void)
{
	static uint16_t ms_counter = 0;
	static uint8_t key_counter = 0;
	static uint8_t ui_counter = 0;

	if (TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)
	{
		// 1秒标志
		ms_counter++;
		if (ms_counter >= 1000) {
			ms_counter = 0;
			second_flag = 1;
		}

		// 20ms按键扫描标志
		key_counter++;
		if (key_counter >= 20) {
			key_counter = 0;
			key_scan_flag = 1;
		}

		// 100ms界面刷新标志
		ui_counter++;
		if (ui_counter >= 100) {
			ui_counter = 0;
			ui_update_flag = 1;
		}

		TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
	}
}

/**
 * @brief  TIM2初始化（1ms定时器）
 */
void TIM2_Init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
	TIM_TimeBaseStructure.TIM_Period = 1000 - 1;          // 1ms
	TIM_TimeBaseStructure.TIM_Prescaler = 72 - 1;         // 72MHz/72=1MHz
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);

	TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);
	TIM_Cmd(TIM2, ENABLE);

	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
}

/**
 * @brief  硬件初始化
 */
void Hardware_Init(void)
{
	// 基础外设
	OLED_Init();
	Key_Init();
	LED_Init();
	Relay_Init();
	StepperMotor_Init();

	// 传感器
	DHT11_Init();
	Photoresistor_Init();
	HC_SR501_Init();

	// 定时器
	TIM2_Init();
}

/**
 * @brief  系统初始化
 */
void System_Init(void)
{
	// System模块初始化
	SystemMode_Init();
	KeyHandler_Init();
	AutoControl_Init();
	TimerControl_Init();
	CloudControl_Init();

	// 显示启动信息
	OLED_ShowString(1, 1, "Smart Light Sys");
	OLED_ShowString(2, 1, "Initializing...");
	Delay_ms(1000);
}

/**
 * @brief  WiFi和MQTT连接
 */
void Network_Init(void)
{
	OLED_ShowString(3, 1, "Connecting WiFi");
	uint8_t result = ESP8266_InitAndConnect();

	if (result == 2) {
		// WiFi和MQTT都连接成功
		g_system.mqtt_connected = 1;
		OLED_ShowString(4, 1, "MQTT: OK");
	} else if (result == 1) {
		// 仅WiFi连接成功
		g_system.mqtt_connected = 0;
		OLED_ShowString(4, 1, "WiFi:OK MQTT:NO");
	} else {
		// WiFi连接失败
		g_system.mqtt_connected = 0;
		OLED_ShowString(4, 1, "WiFi: Failed");
	}

	Delay_ms(2000);
	OLED_Clear();
}

/**
 * @brief  传感器数据读取
 */
void Sensor_Read(void)
{
	// 读取温湿度
	DHT11_ReadData(&g_system.temperature, &g_system.humidity);

	// 读取光照强度
	g_system.light_percent = Photoresistor_Read();

	// 读取人体红外
	g_system.human_detected = HC_SR501_Read();
}

/**
 * @brief  主函数
 */
int main(void)
{
	// 1. 硬件初始化
	Hardware_Init();

	// 2. 系统初始化
	System_Init();

	// 3. 网络初始化
	Network_Init();

	// 主循环计数器
	uint8_t upload_counter = 0;

	while (1)
	{
		// ========== 1秒任务 ==========
		if (second_flag) {
			second_flag = 0;

			// 读取传感器
			Sensor_Read();

			// 定时器倒计时
			TimerControl_Tick();

			// 自动控制
			if (g_system.system_mode == MODE_AUTO) {
				AutoControl_Process();
			}

			// 上传数据到云平台（每10秒）
			if (g_system.mqtt_connected) {
				upload_counter++;
				if (upload_counter >= 10) {
					CloudControl_UploadStatus();
					upload_counter = 0;
				}
			}
		}

		// ========== 20ms任务：按键扫描 ==========
		if (key_scan_flag) {
			key_scan_flag = 0;

			uint8_t key = Key_GetNum();
			if (key) {
				KeyHandler_Process(key);
			}
		}

		// ========== 100ms任务：OLED刷新 ==========
		if (ui_update_flag) {
			ui_update_flag = 0;
			UI_Update();
		}

		// ========== 实时任务：云平台命令解析 ==========
		if (g_system.mqtt_connected) {
			CloudCommand_t cloud_cmd;
			if (ESP8266_ParseCloudCommand(&cloud_cmd)) {
				CloudControl_ExecuteCommand(&cloud_cmd);
			}
		}
	}
}

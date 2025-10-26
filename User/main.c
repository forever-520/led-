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
#include "dht11.h"
#include "LightSensor.h"
#include "HC-SR501.h"
#include "Relay.h"
#include "StepperMotor.h"
#include "Serial.h"
#include "esp8266.h"

// System模块
#include "SystemMode.h"
#include "UI.h"
#include "KeyHandler.h"
#include "AutoControl.h"
#include "TimerControl.h"
#include "CloudControl.h"
#include "VoiceControl.h"

// 定时器标志
volatile uint8_t second_flag = 0;      // 1秒标志
volatile uint8_t key_scan_flag = 0;    // 20ms按键扫描标志
volatile uint8_t ui_update_flag = 0;   // 100ms界面刷新标志

/**
 * @brief  TIM1中断服务函数（1ms定时器）
 * @note   使用TIM1高级定时器，避免与TIM2/TIM3（LED PWM）和TIM4（计时）冲突
 */
void TIM1_UP_IRQHandler(void)
{
	static uint16_t ms_counter = 0;
	static uint8_t key_counter = 0;
	static uint8_t ui_counter = 0;

	if (TIM_GetITStatus(TIM1, TIM_IT_Update) != RESET)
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

		TIM_ClearITPendingBit(TIM1, TIM_IT_Update);
	}
}

/**
 * @brief  TIM1初始化（1ms定时器）
 */
void TIM1_Init(void)
{
	// TIM1是高级定时器，时钟在APB2上（72MHz）
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);

	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
	TIM_TimeBaseStructure.TIM_Period = 1000 - 1;          // 1ms
	TIM_TimeBaseStructure.TIM_Prescaler = 72 - 1;         // 72MHz/72=1MHz
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;      // 高级定时器需要设置重复计数器
	TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStructure);

	TIM_ITConfig(TIM1, TIM_IT_Update, ENABLE);
	TIM_Cmd(TIM1, ENABLE);

	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = TIM1_UP_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
}

/**
 * @brief  传感器数据读取
 */
void Sensor_Read(void)
{
	// 读取温湿度
	DHT11_Read_Data(&g_system.temperature, &g_system.humidity);

	// 读取光照强度
	g_system.light_percent = LightSensor_ReadPercent();

	// 读取人体红外
	g_system.human_detected = HC_SR501_Read();
}

int main(void)
{
	// 配置NVIC优先级分组
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

	// ========== 硬件初始化 ==========
	OLED_Init();
	Key_Init();
	LED_PWM_Init();
	Relay_Init();
	StepperMotor_Init();
	DHT11_Init();
	LightSensor_Init();
	HC_SR501_Init();
	Serial_Init();
	Serial2_Init();

	// 1ms定时器（使用TIM1避免与LED PWM和Timer冲突）
	TIM1_Init();

	// ========== 系统初始化 ==========
	SystemMode_Init();
	KeyHandler_Init();
	AutoControl_Init();
	TimerControl_Init();
	CloudControl_Init();
    VoiceControl_Init();

	// 显示启动信息
	OLED_ShowString(1, 1, "Smart Light Sys");
	OLED_ShowString(2, 1, "Initializing...");
	Serial2_Printf("System Initialized\r\n");
	Delay_ms(1000);

	// ========== 网络初始化 ==========
	OLED_ShowString(3, 1, "Connecting WiFi");
	Serial2_Printf("Connecting to WiFi...\r\n");
	uint8_t result = ESP8266_InitAndConnect();

	if (result == 2) {
		g_system.mqtt_connected = 1;
		OLED_ShowString(4, 1, "MQTT: OK");
		Serial2_Printf("MQTT Connected!\r\n");
	} else if (result == 1) {
		g_system.mqtt_connected = 0;
		OLED_ShowString(4, 1, "WiFi:OK MQTT:NO");
		Serial2_Printf("WiFi OK, MQTT Failed\r\n");
	} else {
		g_system.mqtt_connected = 0;
		OLED_ShowString(4, 1, "WiFi: Failed");
		Serial2_Printf("WiFi Failed\r\n");
	}

	Delay_ms(2000);
	OLED_Clear();

	// ========== 主循环 ==========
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

			// 上传数据到云平台（每2秒）
			if (g_system.mqtt_connected) {
				upload_counter++;
				if (upload_counter >= 2) {
					CloudControl_UploadStatus();
					Serial2_Printf("Data uploaded to cloud\r\n");
					upload_counter = 0;
				}
			}
		}

		// ========== 20ms任务：按键扫描 ==========
		if (key_scan_flag) {
			key_scan_flag = 0;

			KeyEvent_t event = Key_Scan();
			if (event.key_num != KEY_NONE) {
				KeyHandler_ProcessEvent(event);
				Serial2_Printf("Key %d %s\r\n", event.key_num,
					event.key_type == KEY_TYPE_LONG ? "LONG" : "SHORT");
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
				// 应答：收到并执行，回复 yes
				if (cloud_cmd.request_id[0] != '\0') {
					if (ESP8266_PublishCommandYes(cloud_cmd.request_id)) {
						Serial2_Printf("CMD RESP yes sent\r\n");
					} else {
						Serial2_Printf("CMD RESP send fail\r\n");
					}
				}
				Serial2_Printf("Cloud command executed\r\n");
			}
		}

		// ========== 实时任务：语音命令处理 ==========
		VoiceControl_Process();
	}
}

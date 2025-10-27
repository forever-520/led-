/**
 ******************************************************************************
 * @file    main_refactored.c
 * @brief   智能灯光系统主程序（重构版本）
 * @note    本文件是系统的另一个版本，主要差异：
 *          - 使用 TIM2 定时器替代 TIM1
 *          - 使用 Photoresistor 光敏电阻模块替代 LightSensor
 *          - 代码结构更加模块化（独立的硬件初始化、系统初始化、网络初始化函数）
 *
 *          系统功能：
 *          - 三种工作模式：Manual（手动）/Auto（自动）/Remote（远程）
 *          - 支持定时器功能、云平台通信、OLED实时显示
 *          - 集成温湿度、光照、人体红外等多种传感器
 ******************************************************************************
 */

/* 标准库和MCU头文件 */
#include "stm32f10x.h"                 // STM32F10x 标准外设库头文件

/* 硬件驱动头文件 */
#include "Delay.h"                     // 延时函数库
#include "OLED.h"                      // OLED 显示屏驱动
#include "Key.h"                       // 按键驱动
#include "LED.h"                       // LED 灯控制
#include "DHT11.h"                     // DHT11 温湿度传感器驱动
#include "Photoresistor.h"             // 光敏电阻传感器驱动
#include "HC-SR501.h"                  // HC-SR501 人体红外传感器驱动
#include "Relay.h"                     // 继电器控制
#include "StepperMotor.h"              // 步进电机控制（用于窗帘等）
#include "esp8266.h"                   // ESP8266 WiFi 模块驱动

/* 系统功能模块头文件 */
#include "SystemMode.h"                // 系统模式管理（手动/自动/远程）
#include "UI.h"                        // 用户界面显示
#include "KeyHandler.h"                // 按键事件处理
#include "AutoControl.h"               // 自动控制逻辑
#include "TimerControl.h"              // 定时器控制功能
#include "CloudControl.h"              // 云平台控制

/* 全局定时器标志位 */
volatile uint8_t second_flag = 0;      // 1秒标志位，用于秒级任务调度
volatile uint8_t key_scan_flag = 0;    // 20ms按键扫描标志位，用于按键消抖
volatile uint8_t ui_update_flag = 0;   // 100ms界面刷新标志位，用于OLED显示更新

/**
 * @brief  TIM2中断服务函数（1ms定时器）
 * @note   使用TIM2通用定时器实现1ms周期中断，用于多任务时间片调度
 *         每1ms触发一次中断，生成不同周期的任务标志位
 * @param  None
 * @retval None
 */
void TIM2_IRQHandler(void)
{
	static uint16_t ms_counter = 0;     // 毫秒计数器，用于生成1秒标志
	static uint8_t key_counter = 0;     // 按键扫描计数器，用于生成20ms标志
	static uint8_t ui_counter = 0;      // 界面更新计数器，用于生成100ms标志

	if (TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)
	{
		// 1秒标志位生成（1000ms = 1秒）
		ms_counter++;
		if (ms_counter >= 1000) {
			ms_counter = 0;
			second_flag = 1;            // 置位1秒标志，用于传感器读取和数据上传
		}

		// 20ms按键扫描标志位生成（用于按键消抖）
		key_counter++;
		if (key_counter >= 20) {
			key_counter = 0;
			key_scan_flag = 1;          // 置位20ms标志，触发按键扫描
		}

		// 100ms界面刷新标志位生成（避免频繁刷新OLED）
		ui_counter++;
		if (ui_counter >= 100) {
			ui_counter = 0;
			ui_update_flag = 1;         // 置位100ms标志，触发OLED界面更新
		}

		TIM_ClearITPendingBit(TIM2, TIM_IT_Update);  // 清除中断标志位
	}
}

/**
 * @brief  TIM2初始化（1ms定时器）
 * @note   配置TIM2为1ms周期的定时器，用于系统任务调度
 *         TIM2是通用定时器，时钟源来自APB1（36MHz，经过倍频后为72MHz）
 * @param  None
 * @retval None
 */
void TIM2_Init(void)
{
	// 使能TIM2时钟（TIM2是通用定时器，时钟源在APB1上）
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

	// 配置定时器基本参数
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
	TIM_TimeBaseStructure.TIM_Period = 1000 - 1;          // 自动重装载值：1000，产生1ms周期
	TIM_TimeBaseStructure.TIM_Prescaler = 72 - 1;         // 预分频器：72分频，72MHz/72=1MHz（1us计数周期）
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;  // 时钟分频因子：不分频
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  // 向上计数模式
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);       // 初始化TIM2

	// 使能TIM2更新中断
	TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);
	// 启动TIM2定时器
	TIM_Cmd(TIM2, ENABLE);

	// 配置NVIC中断优先级
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;              // TIM2中断通道
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;    // 抢占优先级2（较低优先级）
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;           // 子优先级1
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;              // 使能中断通道
	NVIC_Init(&NVIC_InitStructure);                              // 初始化NVIC
}

/**
 * @brief  硬件外设初始化
 * @note   初始化所有硬件外设，包括显示、输入、输出和传感器模块
 * @param  None
 * @retval None
 */
void Hardware_Init(void)
{
	// 基础外设初始化
	OLED_Init();                    // 初始化OLED显示屏（用于显示系统信息）
	Key_Init();                     // 初始化按键（用于用户交互）
	LED_Init();                     // 初始化LED灯控制
	Relay_Init();                   // 初始化继电器（用于控制大功率设备）
	StepperMotor_Init();            // 初始化步进电机（用于窗帘控制等）

	// 传感器模块初始化
	DHT11_Init();                   // 初始化DHT11温湿度传感器
	Photoresistor_Init();           // 初始化光敏电阻传感器
	HC_SR501_Init();                // 初始化人体红外传感器

	// 定时器初始化
	TIM2_Init();                    // 初始化1ms系统定时器（用于任务调度）
}

/**
 * @brief  系统功能模块初始化
 * @note   初始化所有软件功能模块，并显示启动信息
 * @param  None
 * @retval None
 */
void System_Init(void)
{
	// 系统功能模块初始化
	SystemMode_Init();              // 初始化系统模式管理（手动/自动/远程模式）
	KeyHandler_Init();              // 初始化按键处理模块
	AutoControl_Init();             // 初始化自动控制逻辑
	TimerControl_Init();            // 初始化定时器控制功能
	CloudControl_Init();            // 初始化云平台控制模块

	// 在OLED上显示启动信息
	OLED_ShowString(1, 1, "Smart Light Sys");    // 第1行显示系统名称
	OLED_ShowString(2, 1, "Initializing...");    // 第2行显示初始化状态
	Delay_ms(1000);                              // 延时1秒，让用户看到启动信息
}

/**
 * @brief  WiFi和MQTT网络连接初始化
 * @note   连接WiFi热点并建立MQTT连接，显示连接状态
 * @param  None
 * @retval None
 */
void Network_Init(void)
{
	// 在OLED上显示WiFi连接提示
	OLED_ShowString(3, 1, "Connecting WiFi");         // 第3行显示WiFi连接状态

	// 初始化ESP8266并连接WiFi和MQTT
	// 返回值：0=WiFi失败，1=WiFi成功但MQTT失败，2=WiFi和MQTT都成功
	uint8_t result = ESP8266_InitAndConnect();

	// 根据连接结果更新系统状态和显示信息
	if (result == 2) {
		// WiFi和MQTT都连接成功
		g_system.mqtt_connected = 1;                  // 标记MQTT已连接
		OLED_ShowString(4, 1, "MQTT: OK");            // 第4行显示MQTT连接成功
	} else if (result == 1) {
		// 仅WiFi连接成功，MQTT连接失败
		g_system.mqtt_connected = 0;                  // 标记MQTT未连接
		OLED_ShowString(4, 1, "WiFi:OK MQTT:NO");     // 显示WiFi成功但MQTT失败
	} else {
		// WiFi连接失败
		g_system.mqtt_connected = 0;                  // 标记MQTT未连接
		OLED_ShowString(4, 1, "WiFi: Failed");        // 显示WiFi连接失败
	}

	Delay_ms(2000);                                   // 延时2秒，让用户看到连接结果
	OLED_Clear();                                     // 清除OLED屏幕，准备显示运行信息
}

/**
 * @brief  传感器数据读取
 * @note   定期读取所有传感器数据并更新到系统状态结构体中
 * @param  None
 * @retval None
 */
void Sensor_Read(void)
{
	// 读取DHT11温湿度传感器数据
	// 温度范围：0-50°C，湿度范围：20%-90%RH
	DHT11_ReadData(&g_system.temperature, &g_system.humidity);

	// 读取光敏电阻传感器数据（百分比形式，0-100%）
	// 数值越大表示光照越强
	g_system.light_percent = Photoresistor_Read();

	// 读取人体红外传感器状态
	// 返回1表示检测到人体，返回0表示未检测到
	g_system.human_detected = HC_SR501_Read();
}

/**
 * @brief  主函数
 * @note   系统入口，完成初始化后进入主循环
 *         主循环采用时间片轮询方式，实现多任务调度
 * @param  None
 * @retval int 返回值（实际上不会返回）
 */
int main(void)
{
	// 1. 硬件外设初始化
	Hardware_Init();

	// 2. 系统功能模块初始化
	System_Init();

	// 3. 网络连接初始化
	Network_Init();

	// 主循环计数器
	uint8_t upload_counter = 0;                       // 数据上传计数器（每10秒上传一次）

	// ========== 主循环（无限循环） ==========
	while (1)
	{
		// ========== 1秒任务（传感器读取、自动控制、数据上传） ==========
		if (second_flag) {
			second_flag = 0;                          // 清除1秒标志位

			// 读取所有传感器数据（温湿度、光照、人体红外）
			Sensor_Read();

			// 定时器倒计时处理
			TimerControl_Tick();

			// 自动模式下执行自动控制逻辑
			if (g_system.system_mode == MODE_AUTO) {
				AutoControl_Process();                // 根据传感器数据自动控制灯光
			}

			// 上传数据到云平台（每10秒上传一次，避免频繁上传）
			if (g_system.mqtt_connected) {
				upload_counter++;
				if (upload_counter >= 10) {
					CloudControl_UploadStatus();      // 上传系统状态到云平台
					upload_counter = 0;               // 重置上传计数器
				}
			}
		}

		// ========== 20ms任务：按键扫描 ==========
		if (key_scan_flag) {
			key_scan_flag = 0;                        // 清除按键扫描标志位

			// 扫描按键并获取按键编号
			uint8_t key = Key_GetNum();
			if (key) {
				// 有按键按下，处理按键事件
				KeyHandler_Process(key);
			}
		}

		// ========== 100ms任务：OLED界面刷新 ==========
		if (ui_update_flag) {
			ui_update_flag = 0;                       // 清除界面刷新标志位
			UI_Update();                              // 更新OLED显示内容（显示传感器数据和系统状态）
		}

		// ========== 实时任务：云平台命令解析 ==========
		if (g_system.mqtt_connected) {
			CloudCommand_t cloud_cmd;
			// 解析云平台下发的控制命令
			if (ESP8266_ParseCloudCommand(&cloud_cmd)) {
				// 执行云平台命令（如开关灯、调节亮度等）
				CloudControl_ExecuteCommand(&cloud_cmd);
			}
		}
	}
}

/**
 ******************************************************************************
 * @file    esp8266.h
 * @brief   ESP8266 WiFi模块驱动头文件
 * @note    通过串口与ESP8266通信，实现WiFi连接和MQTT协议通信
 *          支持华为云IoTDA物联网平台接入
 *          提供传感器数据上报和云端命令接收功能
 ******************************************************************************
 */

#ifndef __ESP8266_H
#define __ESP8266_H

#include <stdint.h>

/* ============================================================================
   华为云IoTDA平台连接参数
   ============================================================================ */
#define HUAWEI_DEVICE_ID    "68ed06204609c465bf2bfe5d_dev1"                           // 设备ID
#define HUAWEI_CLIENT_ID    "68ed06204609c465bf2bfe5d_dev1_0_0_2025101405"            // 客户端ID
#define HUAWEI_PASSWORD     "36b94ced9c856c6a50e3fef5d2f3caa002aa3282a51ef57d3ed353f166c63b90"  // 设备密钥
#define HUAWEI_SERVER       "33272d6eef.st1.iotda-device.cn-north-4.myhuaweicloud.com" // MQTT服务器地址
#define HUAWEI_PORT         1883                                                      // MQTT端口号

/* ============================================================================
   WiFi连接参数
   ============================================================================ */
#define WIFI_SSID          "OnePlus Ace 2"    // WiFi名称（SSID）
#define WIFI_PASSWORD      "88888888"         // WiFi密码

/* ============================================================================
   基础API函数
   ============================================================================ */

/**
 * @brief  初始化ESP8266模块
 * @param  无
 * @retval 无
 * @note   配置串口通信参数，准备与ESP8266通信
 */
void ESP8266_Init(void);

/**
 * @brief  连接WiFi网络
 * @param  Name: WiFi名称（SSID）
 * @param  Pwd: WiFi密码
 * @retval 0: 连接成功  1: 连接失败
 */
uint8_t ESP8266_ConnectWiFi(uint8_t *Name, uint8_t *Pwd);

/**
 * @brief  配置MQTT用户信息
 * @param  ClientId: 客户端ID
 * @param  Username: 用户名
 * @param  Password: 密码
 * @retval 0: 配置成功  1: 配置失败
 */
uint8_t ESP8266_ConfigUserInfo(uint8_t *ClientId, uint8_t *Username, uint8_t *Password);

/**
 * @brief  配置MQTT连接超时时间
 * @param  Maxtime: 最大保活时间（秒）
 * @retval 0: 配置成功  1: 配置失败
 */
uint8_t ESP8266_ConfigConnectionInfo(uint16_t Maxtime);

/**
 * @brief  连接MQTT服务器
 * @param  TargetUrl: MQTT服务器地址
 * @param  port: MQTT服务器端口
 * @retval 0: 连接成功  1: 连接失败
 */
uint8_t ESP8266_ConnectMQTT(uint8_t *TargetUrl, uint16_t port);

/**
 * @brief  发布数据到MQTT主题
 * @param  DevId: 设备ID
 * @param  JsonPackage: JSON格式的数据包
 * @retval 0: 发布成功  1: 发布失败
 */
uint8_t ESP8266_PublishData(uint8_t *DevId, uint8_t *JsonPackage);

/**
 * @brief  关闭MQTT连接
 * @param  无
 * @retval 0: 关闭成功  1: 关闭失败
 */
uint8_t ESP8266_CloseConnection(void);

/**
 * @brief  发送AT命令并等待响应
 * @param  Cmd: AT命令字符串
 * @param  Res: 期望的响应字符串
 * @param  RetryNum: 重试次数
 * @param  RetryDelayMs: 重试延时（毫秒）
 * @param  TimeoutMs: 超时时间（毫秒）
 * @retval 0: 命令执行成功  1: 命令执行失败
 */
uint8_t ESP8266_SendCmd(const char *Cmd, const char *Res, uint8_t RetryNum, uint16_t RetryDelayMs, uint32_t TimeoutMs);

/**
 * @brief  等待ESP8266响应
 * @param  Res: 期望的响应字符串
 * @param  TimeoutMs: 超时时间（毫秒）
 * @retval 0: 收到期望响应  1: 超时
 */
uint8_t ESP8266_WaitRes(const char *Res, uint32_t TimeoutMs);

/**
 * @brief  清空ESP8266接收缓冲区
 * @param  无
 * @retval 无
 */
void ESP8266_Clear(void);

/* ============================================================================
   云端命令结构体
   ============================================================================ */

/**
 * @brief  云端控制命令结构体
 * @note   用于解析从华为云IoTDA平台下发的控制命令
 *         0xFF表示该字段无效，不需要处理
 */
typedef struct {
    uint8_t cmd;                    // 命令类型（0xFF表示无命令）
    uint8_t system_mode;            // 系统模式：0=手动, 1=自动, 2=远程, 0xFF=忽略
    uint8_t led_ctrl_mode;          // LED模式：0=关闭, 1=冷光, 2=暖光, 3=混合, 0xFF=忽略
    uint8_t led_ctrl_brightness;    // LED亮度：0-100, 0xFF=忽略
    uint8_t motor;                  // 风扇控制：0=关闭, 1=开启, 0xFF=忽略
    uint8_t window_ctrl;            // 窗户控制：0=关闭, 1=打开, 0xFF=忽略
    uint8_t timer_preset;           // 定时器预设值：0-8, 0xFF=忽略
    uint8_t timer_action;           // 定时器动作：0-8, 0xFF=忽略
    uint8_t timer_ctrl;             // 定时器控制：0=停止, 1=启动, 0xFF=忽略
    char    request_id[64];         // 请求ID，用于命令响应
} CloudCommand_t;

/* ============================================================================
   高级辅助函数
   ============================================================================ */

/**
 * @brief  初始化ESP8266并连接到云平台
 * @param  无
 * @retval 0: 初始化成功  1: 初始化失败
 * @note   一键完成WiFi连接、MQTT配置和云平台接入
 */
uint8_t ESP8266_InitAndConnect(void);

/**
 * @brief  发送传感器数据到云平台
 * @param  temp: 温度值
 * @param  humi: 湿度值
 * @param  light: 光照强度
 * @param  motor: 电机状态
 * @retval 0: 发送成功  1: 发送失败
 */
uint8_t ESP8266_SendSensorData(uint8_t temp, uint8_t humi, uint8_t light, uint8_t motor);

/**
 * @brief  发送完整系统状态数据到云平台
 * @param  temp: 温度值
 * @param  humi: 湿度值
 * @param  light: 光照强度
 * @param  mode: 系统模式
 * @param  led_mode: LED模式
 * @param  led_brightness: LED亮度
 * @param  fan_status: 风扇状态
 * @param  window_status: 窗户状态
 * @param  timer_status: 定时器状态
 * @param  timer_remain: 定时器剩余时间
 * @retval 0: 发送成功  1: 发送失败
 */
uint8_t ESP8266_SendSystemData(uint8_t temp, uint8_t humi, uint8_t light,
                                uint8_t mode, uint8_t led_mode, uint8_t led_brightness,
                                uint8_t fan_status, uint8_t window_status,
                                uint8_t timer_status, uint16_t timer_remain);

/* ============================================================================
   命令解析函数
   ============================================================================ */

/**
 * @brief  解析云端命令（简化版）
 * @param  motor_status: 电机状态指针
 * @retval 0: 解析成功  1: 无有效命令
 * @note   此函数为兼容旧版本接口，建议使用ESP8266_ParseCloudCommand()
 */
uint8_t ESP8266_ParseCommand(uint8_t *motor_status);

/**
 * @brief  解析云端控制命令（完整版）
 * @param  cmd: 云端命令结构体指针
 * @retval 0: 解析成功  1: 无有效命令
 * @note   解析从华为云平台接收的JSON格式控制命令
 */
uint8_t ESP8266_ParseCloudCommand(CloudCommand_t *cmd);

/* ============================================================================
   订阅和响应函数
   ============================================================================ */

/**
 * @brief  订阅云端命令主题
 * @param  无
 * @retval 0: 订阅成功  1: 订阅失败
 * @note   订阅华为云IoTDA命令下发主题，用于接收控制命令
 */
uint8_t ESP8266_SubscribeCommands(void);

/**
 * @brief  发布命令响应到云平台
 * @param  request_id: 请求ID
 * @param  jsonPayload: JSON格式的响应数据
 * @retval 0: 发布成功  1: 发布失败
 */
uint8_t ESP8266_PublishCommandResp(const char *request_id, const char *jsonPayload);

/**
 * @brief  发布命令确认响应（简化版）
 * @param  request_id: 请求ID
 * @retval 0: 发布成功  1: 发布失败
 * @note   返回简单的确认响应，表示命令已执行
 */
uint8_t ESP8266_PublishCommandYes(const char *request_id);

#endif

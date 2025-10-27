/**
 ******************************************************************************
 * @file    esp8266.c
 * @brief   ESP8266 WiFi模块驱动实现（支持华为云IoTDA MQTT通信）
 * @note    功能特性：
 *          - WiFi连接管理
 *          - MQTT客户端配置与连接（华为云IoTDA平台）
 *          - 数据上报（传感器数据、系统状态）
 *          - 命令接收与解析（云平台下发的控制指令）
 *          - 命令应答（上报命令执行结果）
 *
 *          通信协议：
 *          - AT指令集与ESP8266交互
 *          - MQTT 3.1.1协议与云平台通信
 *          - JSON格式数据封装
 *
 *          华为云IoTDA主题：
 *          - 属性上报：$oc/devices/{deviceId}/sys/properties/report
 *          - 命令订阅：$oc/devices/{deviceId}/sys/commands/#
 *          - 命令应答：$oc/devices/{deviceId}/sys/commands/response/request_id={requestId}
 ******************************************************************************
 */

#include "stm32f10x.h"
#include "esp8266.h"
#include "Serial.h"
#include "Delay.h"
#include <stdio.h>
#include <string.h>

// 华为云IoTDA设备认证信息
#define HUAWEI_DEVICE_ID    "68ed06204609c465bf2bfe5d_dev1"                      // 设备ID
#define HUAWEI_CLIENT_ID    "68ed06204609c465bf2bfe5d_dev1_0_0_2025101405"      // 客户端ID
#define HUAWEI_PASSWORD     "36b94ced9c856c6a50e3fef5d2f3caa002aa3282a51ef57d3ed353f166c63b90"  // 设备密钥
#define HUAWEI_SERVER       "33272d6eef.st1.iotda-device.cn-north-4.myhuaweicloud.com"  // MQTT服务器地址
#define HUAWEI_PORT         1883                                                 // MQTT端口（非加密）

// 接收缓冲区配置
#define RX_BUFFER_SIZE      512U                    // 接收缓冲区大小
#define DEFAULT_TIMEOUT_MS  1000U                   // 默认超时时间（毫秒）

// 接收缓冲区（存储ESP8266返回的数据）
static uint8_t rx_buffer[RX_BUFFER_SIZE];          // 数据缓冲区
static uint16_t rx_index = 0U;                     // 当前写入位置

/**
 * @brief  清空接收缓冲区（内部函数）
 * @note   将缓冲区清零并重置写入位置
 */
static void esp8266_reset_buffer(void)
{
	memset(rx_buffer, 0, sizeof(rx_buffer));  // 清零缓冲区
	rx_index = 0U;                             // 重置写入位置
}

/**
 * @brief  向接收缓冲区追加一个字节（内部函数）
 * @param  byte 要追加的字节
 * @note   自动添加字符串结束符'\0'，防止缓冲区溢出
 */
static void esp8266_push_byte(uint8_t byte)
{
	// 检查缓冲区是否还有空间（保留1字节给'\0'）
	if (rx_index < (RX_BUFFER_SIZE - 1U))
	{
		rx_buffer[rx_index++] = byte;   // 写入字节
		rx_buffer[rx_index] = '\0';     // 添加字符串结束符
	}
}

/**
 * @brief  从串口读取所有可用数据到缓冲区（内部函数）
 * @note   非阻塞读取，读完所有当前可用数据后立即返回
 */
static void esp8266_poll_uart(void)
{
	// 循环读取直到串口缓冲区为空
	while (Serial_GetRxFlag() == 1U)
	{
		esp8266_push_byte(Serial_GetRxData());
	}
}

/**
 * @brief  检查接收缓冲区是否包含指定字符串（内部函数）
 * @param  token 要查找的字符串
 * @return 1：包含，0：不包含
 */
static uint8_t esp8266_buffer_contains(const char *token)
{
	return (token != NULL && strstr((char *)rx_buffer, token) != NULL) ? 1U : 0U;
}

/**
 * @brief  从MQTT主题中提取request_id（内部函数）
 * @param  str 包含主题的字符串
 * @param  out 输出缓冲区
 * @param  out_size 输出缓冲区大小
 * @return 1：提取成功，0：提取失败
 * @note   用于命令应答时获取请求ID
 *         华为云命令格式：$oc/devices/{id}/sys/commands/response/request_id=xxx
 */
static uint8_t extract_request_id_from_topic(const char *str, char *out, uint16_t out_size)
{
	// 参数检查
	if (out == NULL || out_size == 0U || str == NULL) return 0U;

	// 查找"request_id="标记
	const char *p = strstr(str, "request_id=");
	if (p == NULL) { out[0] = '\0'; return 0U; }

	// 跳过"request_id="
	p += strlen("request_id=");

	// 提取request_id值（直到遇到分隔符）
	uint16_t i = 0U;
	while (*p != '\0' && *p != '"' && *p != ',' && *p != '{' && i < (out_size - 1U)) {
		out[i++] = *p++;
	}
	out[i] = '\0';

	return (i > 0U) ? 1U : 0U;
}

/**
 * @brief  调试输出函数（限制长度，内部函数）
 * @param  s 要输出的字符串
 * @param  max_len 最大输出长度
 * @note   用于调试时打印长字符串，避免阻塞主程序
 */
static void debug_print_limited(const char *s, uint16_t max_len)
{
	if (s == NULL) return;

	// 逐字符输出，最多输出max_len个字符
	for (uint16_t i = 0; i < max_len && s[i] != '\0'; i++)
	{
		Serial2_SendByte((uint8_t)s[i]);
	}
	Serial2_SendString("\r\n");
}

/**
 * @brief  清空ESP8266接收缓冲区
 * @note   在发送新命令前调用，避免旧数据干扰
 */
void ESP8266_Clear(void)
{
	esp8266_reset_buffer();
}

/**
 * @brief  等待ESP8266返回指定字符串
 * @param  Res 期望的响应字符串
 * @param  TimeoutMs 超时时间（毫秒），0表示使用默认值
 * @return 1：收到期望响应，0：超时或收到错误响应
 * @note   自动检测ERROR、FAIL、busy等错误标志
 */
uint8_t ESP8266_WaitRes(const char *Res, uint32_t TimeoutMs)
{
	// 使用默认超时时间
	if (TimeoutMs == 0U)
	{
		TimeoutMs = DEFAULT_TIMEOUT_MS;
	}

	// 轮询等待响应
	uint32_t elapsed = 0U;
	while (elapsed < TimeoutMs)
	{
		esp8266_poll_uart();  // 读取串口数据

		// 检查是否收到期望的响应
		if (Res != NULL && esp8266_buffer_contains(Res))
		{
			return 1U;  // 成功
		}

		// 检查是否收到错误响应
		if (esp8266_buffer_contains("ERROR") ||
			esp8266_buffer_contains("FAIL") ||
			esp8266_buffer_contains("busy"))
		{
			return 0U;  // 失败
		}

		Delay_ms(1U);
		elapsed++;
	}

	// 超时前最后再读取一次
	esp8266_poll_uart();
	return (Res != NULL) ? esp8266_buffer_contains(Res) : 0U;
}

/**
 * @brief  发送AT命令并等待响应（支持重试）
 * @param  Cmd AT命令字符串（如"AT\r\n"）
 * @param  Res 期望的响应字符串（如"OK"）
 * @param  RetryNum 重试次数，0表示只尝试1次
 * @param  RetryDelayMs 重试间隔（毫秒）
 * @param  TimeoutMs 单次等待超时时间（毫秒）
 * @return 1：成功，0：失败
 * @note   自动清空缓冲区，支持失败重试机制
 */
uint8_t ESP8266_SendCmd(const char *Cmd, const char *Res, uint8_t RetryNum, uint16_t RetryDelayMs, uint32_t TimeoutMs)
{
	// 计算实际尝试次数（至少1次）
	uint8_t attempts = (RetryNum == 0U) ? 1U : RetryNum;

	// 循环尝试发送命令
	for (uint8_t i = 0U; i < attempts; i++)
	{
		ESP8266_Clear();           // 清空缓冲区
		Serial_SendString(Cmd);    // 发送AT命令

		// 等待响应
		if (ESP8266_WaitRes(Res, TimeoutMs))
		{
			return 1U;  // 成功
		}

		// 失败后延时再重试（最后一次失败不延时）
		if (RetryDelayMs > 0U && i < attempts - 1)
		{
			Delay_ms(RetryDelayMs);
		}
	}

	return 0U;  // 所有尝试均失败
}

/**
 * @brief  连接WiFi热点
 * @param  Name WiFi名称（SSID）
 * @param  Pwd WiFi密码
 * @return 1：连接成功，0：连接失败
 * @note   使用AT+CWJAP命令连接WiFi
 *         超时时间20秒（WiFi连接通常需要较长时间）
 *         兼容"OK"、"WIFI CONNECTED"、"WIFI GOT IP"多种响应
 */
uint8_t ESP8266_ConnectWiFi(uint8_t *Name, uint8_t *Pwd)
{
	char cmd[128];

	// 构造AT+CWJAP命令
	int written = snprintf(cmd, sizeof(cmd), "AT+CWJAP=\"%s\",\"%s\"\r\n", Name, Pwd);
	if (written < 0 || written >= (int)sizeof(cmd))
	{
		return 0U;  // 命令太长，缓冲区不足
	}

	// 发送连接命令，等待"OK"响应
	if (ESP8266_SendCmd(cmd, "OK", 1U, 0U, 20000U))
	{
		return 1U;  // 连接成功
	}

	// 检查是否收到其他成功标志
	esp8266_poll_uart();
	if (esp8266_buffer_contains("WIFI CONNECTED") || esp8266_buffer_contains("WIFI GOT IP"))
	{
		return 1U;  // 连接成功
	}

	return 0U;  // 连接失败
}

uint8_t ESP8266_ConfigUserInfo(uint8_t *ClientId, uint8_t *Username, uint8_t *Password)
{
	char cmd[256];
	int written = snprintf(cmd, sizeof(cmd),
		"AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"\r\n",
		ClientId, Username, Password);
	if (written < 0 || written >= (int)sizeof(cmd))
	{
		return 0U;
	}

	return ESP8266_SendCmd(cmd, "OK", 1U, 0U, 2000U);
}

uint8_t ESP8266_ConfigConnectionInfo(uint16_t Maxtime)
{
	char cmd[96];
	int written = snprintf(cmd, sizeof(cmd), "AT+MQTTCONNCFG=0,%d,0,\"\",\"\",0,0\r\n", Maxtime);
	if (written < 0 || written >= (int)sizeof(cmd))
	{
		return 0U;
	}

	return ESP8266_SendCmd(cmd, "OK", 1U, 0U, 2000U);
}

uint8_t ESP8266_ConnectMQTT(uint8_t *TargetUrl, uint16_t port)
{
	char cmd[160];
	int written = snprintf(cmd, sizeof(cmd), "AT+MQTTCONN=0,\"%s\",%d,0\r\n", TargetUrl, port);
	if (written < 0 || written >= (int)sizeof(cmd))
	{
		return 0U;
	}

	return ESP8266_SendCmd(cmd, "OK", 1U, 0U, 5000U);
}

/**
  * @brief  订阅华为云命令主题（$oc/devices/<id>/sys/commands/#）
  * @retval 0:失败, 1:成功
  */
uint8_t ESP8266_SubscribeCommands(void)
{
    char cmd[200];
    int written = snprintf(cmd, sizeof(cmd),
                           "AT+MQTTSUB=0,\"$oc/devices/%s/sys/commands/#\",0\r\n",
                           HUAWEI_DEVICE_ID);
    if (written < 0 || written >= (int)sizeof(cmd))
    {
        return 0U;
    }

    // 优先等待 +MQTTSUB:OK，其次兼容返回 OK
    if (ESP8266_SendCmd(cmd, "+MQTTSUB:OK", 1U, 0U, 3000U))
    {
        return 1U;
    }
    return ESP8266_SendCmd(cmd, "OK", 1U, 0U, 3000U);
}

uint8_t ESP8266_PublishData(uint8_t *DevId, uint8_t *JsonPackage)
{
    char cmd[196];
    uint16_t payload_len = (uint16_t)strlen((const char *)JsonPackage);
    // 发送两次JSON数据，所以长度翻倍
    uint16_t total_payload_len = payload_len * 2;

	int written = snprintf(cmd, sizeof(cmd),
		"AT+MQTTPUBRAW=0,\"$oc/devices/%s/sys/properties/report\",%d,0,0\r\n",
		DevId, total_payload_len);
	if (written < 0 || written >= (int)sizeof(cmd))
	{
		return 0U;
	}

	if (ESP8266_SendCmd(cmd, ">", 1U, 0U, 2000U))
	{
		Delay_ms(10U);
		ESP8266_Clear();
		// 连续发送两次JSON数据
		Serial_SendString((const char *)JsonPackage);
		Serial_SendString((const char *)JsonPackage);
		// 等待+MQTTPUB:OK响应
		return ESP8266_WaitRes("+MQTTPUB:OK", 3000U);
	}

	return 0U;
}

// 发布命令应答（raw）
uint8_t ESP8266_PublishCommandResp(const char *request_id, const char *jsonPayload)
{
    if (request_id == NULL || request_id[0] == '\0' || jsonPayload == NULL) {
        return 0U;
    }

    char cmd[256];
    uint16_t payload_len = (uint16_t)strlen(jsonPayload);
    uint16_t total_payload_len = payload_len * 2; // 与上报属性保持一致的发送策略

    int written = snprintf(cmd, sizeof(cmd),
        "AT+MQTTPUBRAW=0,\"$oc/devices/%s/sys/commands/response/request_id=%s\",%d,0,0\r\n",
        HUAWEI_DEVICE_ID, request_id, total_payload_len);
    if (written < 0 || written >= (int)sizeof(cmd)) {
        return 0U;
    }

    if (ESP8266_SendCmd(cmd, ">", 1U, 0U, 2000U))
    {
        Delay_ms(10U);
        ESP8266_Clear();
        Serial_SendString(jsonPayload);
        Serial_SendString(jsonPayload);
        return ESP8266_WaitRes("+MQTTPUB:OK", 3000U);
    }
    return 0U;
}

uint8_t ESP8266_PublishCommandYes(const char *request_id)
{
    char json[128];
    // IoTDA 通用应答格式：包含 result_code，附带简单 paras
    // 注：response_name 可选；此处放置 service_id 便于排查
    snprintf(json, sizeof(json),
             "{\"result_code\":0,\"response_name\":\"stm32\",\"paras\":{\"result\":\"yes\"}}");
    return ESP8266_PublishCommandResp(request_id, json);
}

uint8_t ESP8266_CloseConnection(void)
{
	return ESP8266_SendCmd("AT+MQTTCLEAN=0\r\n", "OK", 1U, 0U, 2000U);
}

void ESP8266_Init(void)
{
	Delay_ms(200U);
	ESP8266_Clear();

	ESP8266_SendCmd("AT\r\n", "OK", 2U, 100U, 1000U);
	ESP8266_SendCmd("ATE0\r\n", "OK", 1U, 0U, 1000U);
	ESP8266_SendCmd("AT+CWMODE=1\r\n", "OK", 1U, 0U, 1000U);
}

/**
  * @brief  ESP8266完整初始化并连接WiFi和MQTT
  * @retval 0:失败, 1:WiFi连接成功, 2:MQTT连接成功
  */
uint8_t ESP8266_InitAndConnect(void)
{
	// 1. ESP8266初始化
	ESP8266_Init();

	// 2. 连接WiFi
	if (ESP8266_ConnectWiFi((uint8_t *)WIFI_SSID, (uint8_t *)WIFI_PASSWORD) != 1)
	{
		return 0;  // WiFi连接失败
	}

	// 3. 配置MQTT用户信息
	if (ESP8266_ConfigUserInfo((uint8_t *)HUAWEI_CLIENT_ID,
		(uint8_t *)HUAWEI_DEVICE_ID, (uint8_t *)HUAWEI_PASSWORD) != 1)
	{
		return 1;  // WiFi连接成功，但MQTT配置失败
	}

	// 4. 配置MQTT连接参数
	if (ESP8266_ConfigConnectionInfo(120) != 1)
	{
		return 1;  // MQTT配置失败
	}

	// 5. 连接MQTT服务器
	if (ESP8266_ConnectMQTT((uint8_t *)HUAWEI_SERVER, HUAWEI_PORT) != 1)
	{
		return 1;  // MQTT连接失败
	}

    // 6. 订阅命令主题，确保能够接收云端下发的命令
    // 订阅命令主题（调试打印已关闭）
    (void)ESP8266_SubscribeCommands();

	return 2;  // 完全成功
}

/**
  * @brief  发送系统数据到华为云（10个上传参数）
  * @param  temp: 温度值
  * @param  humi: 湿度值
  * @param  light: 光强百分比
  * @param  mode: 系统模式（0:Manual, 1:Auto, 2:Remote）
  * @param  led_mode: LED模式（0:OFF, 1:COLD, 2:WARM, 3:MIX）
  * @param  led_brightness: LED亮度（0-100）
  * @param  fan_status: 风扇状态（0:OFF, 1:ON）
  * @param  window_status: 窗户状态（0:CLOSED, 1:OPENING, 2:OPEN, 3:CLOSING）
  * @param  timer_status: 定时器状态（0:STOPPED, 1:RUNNING, 2:FINISHED）
  * @param  timer_remain: 定时器剩余时间（秒）
  * @retval 0:失败, 1:成功
  */
uint8_t ESP8266_SendSystemData(uint8_t temp, uint8_t humi, uint8_t light,
                                uint8_t mode, uint8_t led_mode, uint8_t led_brightness,
                                uint8_t fan_status, uint8_t window_status,
                                uint8_t timer_status, uint16_t timer_remain)
{
	char json[512];
	sprintf(json, "{\"services\":[{\"service_id\":\"stm32\",\"properties\":{"
	              "\"DHT11_T\":%d,\"DHT11_H\":%d,\"Light\":%d,"
	              "\"mode\":%d,\"led_mode\":%d,\"led_brightness\":%d,"
	              "\"fan_status\":%d,\"window_status\":%d,"
	              "\"timer_status\":%d,\"timer_remain\":%d}}]}",
		temp, humi, light, mode, led_mode, led_brightness,
		fan_status, window_status, timer_status, timer_remain);

	return ESP8266_PublishData((uint8_t *)HUAWEI_DEVICE_ID, (uint8_t *)json);
}

/**
  * @brief  发送传感器数据到华为云（兼容旧接口）
  * @retval 0:失败, 1:成功
  */
uint8_t ESP8266_SendSensorData(uint8_t temp, uint8_t humi, uint8_t light, uint8_t motor)
{
	// 简化版本，仅发送4个参数
	char json[256];
	const char *motor_bool = (motor == 0) ? "false" : "true";
	sprintf(json, "{\"services\":[{\"service_id\":\"stm32\",\"properties\":{\"DHT11_T\":%d,\"DHT11_H\":%d,\"Light\":%d,\"motor\":%s}}]}",
		temp, humi, light, motor_bool);

	return ESP8266_PublishData((uint8_t *)HUAWEI_DEVICE_ID, (uint8_t *)json);
}

/**
  * @brief  简单的字符串查找函数（手动实现）
  * @param  haystack: 源字符串
  * @param  needle: 要查找的子字符串
  * @retval 返回子字符串的位置指针，未找到返回NULL
  */
static const char* simple_strstr(const char *haystack, const char *needle)
{
	if (haystack == NULL || needle == NULL)
		return NULL;

	if (*needle == '\0')
		return haystack;

	for (; *haystack != '\0'; haystack++)
	{
		const char *h = haystack;
		const char *n = needle;

		while (*h != '\0' && *n != '\0' && *h == *n)
		{
			h++;
			n++;
		}

		if (*n == '\0')
			return haystack;
	}

	return NULL;
}

/**
  * @brief  从字符串中提取整数参数值
  * @param  str: 包含参数的字符串
  * @param  key: 参数名（如"motor"）
  * @retval 参数值，解析失败返回0xFF
  */
static uint8_t extract_int_value(const char *str, const char *key)
{
	char search_key[32];
	sprintf(search_key, "\"%s\":", key);

	const char *key_pos = simple_strstr(str, search_key);
	if (key_pos == NULL)
		return 0xFF;

	// 跳过"key":
	key_pos += strlen(search_key);

	// 跳过空格
	while (*key_pos == ' ')
		key_pos++;

	// 读取数字（支持多位数）
	uint8_t value = 0;
	while (*key_pos >= '0' && *key_pos <= '9')
	{
		value = value * 10 + (*key_pos - '0');
		key_pos++;
	}

	return value;
}

/**
  * @brief  从字符串中提取motor参数值（兼容旧代码）
  */
static uint8_t extract_motor_value(const char *str)
{
	return extract_int_value(str, "motor");
}

/**
  * @brief  解析云平台命令（6个参数）
  * @param  cmd: 输出参数，存储解析出的命令
  * @retval 0:没有收到命令或解析失败, 1:解析成功
  */
uint8_t ESP8266_ParseCloudCommand(CloudCommand_t *cmd)
{
    // 从串口接收缓冲区读取数据
    esp8266_poll_uart();

    // 检查是否收到命令（包含"/sys/commands/"）
    const char *cmd_pos = simple_strstr((char *)rx_buffer, "/sys/commands/");
    if (cmd_pos == NULL)
        return 0;

    // 查找JSON数据（从'{'开始）
    const char *json_pos = simple_strstr(cmd_pos, "{");
    if (json_pos == NULL)
        return 0;

    // 保护：等待完整JSON（至少包含一个闭合的'}'在本帧内）
    const char *json_end = strrchr((const char *)rx_buffer, '}');
    if (json_end == NULL || json_end < json_pos)
    {
        return 0; // 数据未到齐，等待下一轮
    }

    // 调试打印关闭：如需查看命令，可临时打开以下两行
    // Serial2_SendString("[RX CMD]: ");
    // debug_print_limited(cmd_pos, 200);

    // 提取 request_id
    cmd->request_id[0] = '\0';
    (void)extract_request_id_from_topic(cmd_pos, cmd->request_id, sizeof(cmd->request_id));

    // 提取所有参数（未设置的参数返回0xFF）
    cmd->cmd = extract_int_value(json_pos, "cmd");
    cmd->system_mode = extract_int_value(json_pos, "system_mode");
    cmd->led_ctrl_mode = extract_int_value(json_pos, "led_ctrl_mode");
	cmd->led_ctrl_brightness = extract_int_value(json_pos, "led_ctrl_brightness");
	cmd->motor = extract_int_value(json_pos, "motor");
	cmd->window_ctrl = extract_int_value(json_pos, "window_ctrl");
	cmd->timer_preset = extract_int_value(json_pos, "timer_preset");
	cmd->timer_action = extract_int_value(json_pos, "timer_action");
	cmd->timer_ctrl = extract_int_value(json_pos, "timer_ctrl");

	// 清空缓冲区，避免重复解析
	ESP8266_Clear();

	return 1;
}

/**
  * @brief  解析华为云下发的命令（兼容旧接口）
  * @param  motor_status: 输出参数，存储解析出的motor状态
  * @retval 0:没有收到命令或解析失败, 1:解析成功
  * @note   命令格式：len:165,Data:f$oc/devices/xxx/sys/commands/request_id=xxx{"paras":{"motor":0},"service_id":"stm32","command_name":null}
  */
uint8_t ESP8266_ParseCommand(uint8_t *motor_status)
{
	// 从串口接收缓冲区读取数据
	esp8266_poll_uart();

	// 检查是否收到命令（包含"/sys/commands/"）
	const char *cmd_pos = simple_strstr((char *)rx_buffer, "/sys/commands/");
	if (cmd_pos == NULL)
		return 0;

	// 查找JSON数据（从'{'开始）
	const char *json_pos = simple_strstr(cmd_pos, "{");
	if (json_pos == NULL)
		return 0;

	// 提取motor参数
	uint8_t motor_val = extract_motor_value(json_pos);
	if (motor_val == 0xFF)
		return 0;

	*motor_status = motor_val;

	// 清空缓冲区，避免重复解析
	ESP8266_Clear();

	return 1;
}

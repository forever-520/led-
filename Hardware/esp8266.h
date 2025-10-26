#ifndef __ESP8266_H
#define __ESP8266_H

#include <stdint.h>

// Huawei IoTDA connection params
#define HUAWEI_DEVICE_ID    "68ed06204609c465bf2bfe5d_dev1"
#define HUAWEI_CLIENT_ID    "68ed06204609c465bf2bfe5d_dev1_0_0_2025101405"
#define HUAWEI_PASSWORD     "36b94ced9c856c6a50e3fef5d2f3caa002aa3282a51ef57d3ed353f166c63b90"
#define HUAWEI_SERVER       "33272d6eef.st1.iotda-device.cn-north-4.myhuaweicloud.com"
#define HUAWEI_PORT         1883

// WiFi params
#define WIFI_SSID          "OnePlus Ace 2"
#define WIFI_PASSWORD      "88888888"

// Basic APIs
void ESP8266_Init(void);
uint8_t ESP8266_ConnectWiFi(uint8_t *Name, uint8_t *Pwd);
uint8_t ESP8266_ConfigUserInfo(uint8_t *ClientId, uint8_t *Username, uint8_t *Password);
uint8_t ESP8266_ConfigConnectionInfo(uint16_t Maxtime);
uint8_t ESP8266_ConnectMQTT(uint8_t *TargetUrl, uint16_t port);
uint8_t ESP8266_PublishData(uint8_t *DevId, uint8_t *JsonPackage);
uint8_t ESP8266_CloseConnection(void);
uint8_t ESP8266_SendCmd(const char *Cmd, const char *Res, uint8_t RetryNum, uint16_t RetryDelayMs, uint32_t TimeoutMs);
uint8_t ESP8266_WaitRes(const char *Res, uint32_t TimeoutMs);
void ESP8266_Clear(void);

// Cloud command structure
typedef struct {
    uint8_t cmd;                    // command type (0xFF: none)
    uint8_t system_mode;            // 0:Manual,1:Auto,2:Remote, 0xFF:ignore
    uint8_t led_ctrl_mode;          // 0:OFF,1:COLD,2:WARM,3:MIX, 0xFF:ignore
    uint8_t led_ctrl_brightness;    // 0..100, 0xFF:ignore
    uint8_t motor;                  // 0:off,1:on (fan), 0xFF:ignore
    uint8_t window_ctrl;            // 0:close,1:open, 0xFF:ignore
    uint8_t timer_preset;           // 0..8, 0xFF:ignore
    uint8_t timer_action;           // 0..8, 0xFF:ignore
    uint8_t timer_ctrl;             // 0:stop,1:start, 0xFF:ignore
    char    request_id[64];         // request id for response topic
} CloudCommand_t;

// High level helpers
uint8_t ESP8266_InitAndConnect(void);
uint8_t ESP8266_SendSensorData(uint8_t temp, uint8_t humi, uint8_t light, uint8_t motor);
uint8_t ESP8266_SendSystemData(uint8_t temp, uint8_t humi, uint8_t light,
                                uint8_t mode, uint8_t led_mode, uint8_t led_brightness,
                                uint8_t fan_status, uint8_t window_status,
                                uint8_t timer_status, uint16_t timer_remain);

// Parsing
uint8_t ESP8266_ParseCommand(uint8_t *motor_status);
uint8_t ESP8266_ParseCloudCommand(CloudCommand_t *cmd);

// Subscribe and command response
uint8_t ESP8266_SubscribeCommands(void);
uint8_t ESP8266_PublishCommandResp(const char *request_id, const char *jsonPayload);
uint8_t ESP8266_PublishCommandYes(const char *request_id);

#endif

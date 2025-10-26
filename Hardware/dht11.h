#ifndef __DHT11_H
#define __DHT11_H
#include <stdint.h>

// DHT11初始化
void DHT11_Init(void);

// 读取温湿度数据
// temp: 温度值指针
// humi: 湿度值指针
// 返回值: 0表示成功, 1表示失败
uint8_t DHT11_Read_Data(uint8_t *temp, uint8_t *humi);

#endif

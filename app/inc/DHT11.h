// dht11.h
#ifndef __DHT11_H
#define __DHT11_H

#include "main.h"



// DHT11引脚定义,根据实际硬件修改
#define DHT11_GPIO_PORT     GPIOB
#define DHT11_GPIO_PIN      GPIO_Pin_1
#define DHT11_GPIO_CLK      RCC_APB2Periph_GPIOB

// 读取引脚电平
#define DHT11_READ()        GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN)

// 超时时间定义(微秒)
#define DHT11_TIMEOUT_US    1000

// 错误码定义
typedef enum {
    DHT11_OK = 0,           // 读取成功
    DHT11_ERROR_TIMEOUT,    // 超时错误
    DHT11_ERROR_CHECKSUM    // 校验和错误
} dht11_status_t;

// DHT11数据结构
typedef struct {
    uint8_t humidity_int;       // 湿度整数部分
    uint8_t humidity_decimal;   // 湿度小数部分
    uint8_t temperature_int;    // 温度整数部分
    uint8_t temperature_decimal;// 温度小数部分
    uint8_t checksum;           // 校验和
} dht11_data_t;

// 函数声明
void dht11_init(void);
dht11_status_t dht11_read(dht11_data_t *data);

#endif

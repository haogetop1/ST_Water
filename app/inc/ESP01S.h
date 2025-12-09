/**
 * @file    esp01s.h
 * @brief   ESP-01S WiFi模块驱动头文件
 * @details 使用USART2与ESP-01S通信，支持AP模式TCP服务器
 * 
 * 硬件连接：
 * - ESP-01S TX -> PA3 (USART2_RX)
 * - ESP-01S RX -> PA2 (USART2_TX)
 * - 波特率: 115200
 */

#ifndef __ESP01S_H__
#define __ESP01S_H__

#if defined(__cplusplus)
extern "C" {
#endif

#include "stm32f10x.h"

/*============================================================================*/
/*                              宏定义                                        */
/*============================================================================*/

/* 串口配置 - 使用USART1 */
#define ESP_USART               USART1
#define ESP_USART_CLK           RCC_APB2Periph_USART1
#define ESP_USART_IRQn          USART1_IRQn
#define ESP_USART_IRQHandler    USART1_IRQHandler
#define ESP_BAUDRATE            115200

/* GPIO配置 - USART1: PA9(TX), PA10(RX) */
#define ESP_GPIO_CLK            RCC_APB2Periph_GPIOA
#define ESP_TX_PORT             GPIOA
#define ESP_TX_PIN              GPIO_Pin_9      /* MCU TX -> ESP RX */
#define ESP_RX_PORT             GPIOA
#define ESP_RX_PIN              GPIO_Pin_10     /* MCU RX <- ESP TX */

/* 控制引脚配置 */
#define ESP_IO0_PORT            GPIOA
#define ESP_IO0_PIN             GPIO_Pin_5      /* IO0引脚（启动模式选择）*/
#define ESP_RST_PORT            GPIOA
#define ESP_RST_PIN             GPIO_Pin_6      /* RST复位引脚 */

/* 缓冲区配置 */
#define ESP_RX_BUF_SIZE         256     /* 接收缓冲区大小 */
#define ESP_TX_BUF_SIZE         128     /* 发送缓冲区大小 */

/* AP模式配置 */
#define ESP_AP_SSID             "ESP-01S"       /* WiFi热点名称 */
#define ESP_AP_PASSWORD         "12345678"      /* WiFi密码 */
#define ESP_AP_PORT             5000            /* TCP服务器端口 */

/* 超时配置（毫秒）*/
#define ESP_TIMEOUT_SHORT       1000    /* 短超时（普通AT指令）*/
#define ESP_TIMEOUT_MEDIUM      3000    /* 中超时（复位等）*/
#define ESP_TIMEOUT_LONG        10000   /* 长超时（连接WiFi等）*/

/*============================================================================*/
/*                              类型定义                                      */
/*============================================================================*/

/* ESP模块状态 */
typedef enum {
    ESP_OK = 0,             /* 操作成功 */
    ESP_ERROR,              /* 一般错误 */
    ESP_TIMEOUT,            /* 超时 */
    ESP_BUSY                /* 模块忙 */
} esp_status_t;

/* 客户端数据结构 */
typedef struct {
    uint8_t client_id;              /* 客户端ID (0-4) */
    uint8_t data_len;               /* 数据长度 */
    uint8_t data[ESP_RX_BUF_SIZE];  /* 接收到的数据 */
    uint8_t has_data;               /* 是否有新数据 */
} esp_client_data_t;

/* 连接状态 */
typedef enum {
    ESP_CONN_NONE = 0,      /* 无连接 */
    ESP_CONN_WIFI,          /* WiFi已连接 */
    ESP_CONN_TCP            /* TCP已连接 */
} esp_conn_state_t;

/*============================================================================*/
/*                              函数声明                                      */
/*============================================================================*/

/**
 * @brief  ESP-01S模块初始化
 * @note   初始化串口和GPIO
 */
void esp_init(void);

/**
 * @brief  配置AP模式并启动TCP服务器
 * @return ESP_OK=成功, 其他=失败
 */
esp_status_t esp_start_ap_server(void);

/**
 * @brief  ESP模块轮询处理（主循环调用）
 * @note   非阻塞式，处理接收数据和连接状态
 */
void esp_poll(void);

/**
 * @brief  检查是否有客户端数据
 * @param  client_data: 输出参数，客户端数据
 * @return 1=有数据, 0=无数据
 */
uint8_t esp_get_client_data(esp_client_data_t *client_data);

/**
 * @brief  向客户端发送数据
 * @param  client_id: 客户端ID
 * @param  data: 要发送的数据
 * @return ESP_OK=成功, 其他=失败
 */
esp_status_t esp_send_to_client(uint8_t client_id, const char *data);

/**
 * @brief  获取当前连接状态
 * @return 连接状态枚举值
 */
esp_conn_state_t esp_get_conn_state(void);

/**
 * @brief  发送AT指令并等待响应
 * @param  cmd: AT指令（不含\r\n）
 * @param  ack: 期望的响应字符串
 * @param  timeout_ms: 超时时间（毫秒）
 * @return ESP_OK=收到期望响应, ESP_TIMEOUT=超时
 */
esp_status_t esp_send_cmd(const char *cmd, const char *ack, uint32_t timeout_ms);

/**
 * @brief  清空接收缓冲区
 */
void esp_clear_buffer(void);

/**
 * @brief  获取接收缓冲区内容
 * @return 缓冲区指针
 */
const char* esp_get_buffer(void);

#if defined(__cplusplus)
}
#endif

#endif /* __ESP01S_H__ */

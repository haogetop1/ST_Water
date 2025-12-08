// esp01s.h
#ifndef __ESP01S_H
#define __ESP01S_H
#include "main.h"


// ESP-01S使用的串口定义(根据实际情况修改)
#define ESP01S_USART                USART2
#define ESP01S_USART_CLK            RCC_APB1Periph_USART2
#define ESP01S_USART_BAUDRATE       115200

#define ESP01S_GPIO_CLK             RCC_APB2Periph_GPIOA
#define ESP01S_TX_GPIO_PORT         GPIOA
#define ESP01S_TX_GPIO_PIN          GPIO_Pin_2
#define ESP01S_RX_GPIO_PORT         GPIOA
#define ESP01S_RX_GPIO_PIN          GPIO_Pin_3

// 接收缓冲区大小
#define ESP01S_RX_BUFFER_SIZE       512

// 超时时间定义(毫秒)
#define ESP01S_TIMEOUT_SHORT        1000    // 短超时(一般AT指令)
#define ESP01S_TIMEOUT_LONG         10000   // 长超时(连接WIFI等)

// 错误码定义
typedef enum {
    ESP01S_OK = 0,              // 成功
    ESP01S_ERROR,               // 一般错误
    ESP01S_TIMEOUT,             // 超时
    ESP01S_BUFFER_FULL,         // 缓冲区满
    ESP01S_NOT_CONNECTED        // 未连接
} esp01s_status_t;

// WIFI模式
typedef enum {
    ESP01S_MODE_STATION = 1,    // STA模式(客户端)
    ESP01S_MODE_AP = 2,          // AP模式(热点)
    ESP01S_MODE_BOTH = 3         // STA+AP模式
} esp01s_wifi_mode_t;

// 连接类型
typedef enum {
    ESP01S_CONN_TCP = 0,
    ESP01S_CONN_UDP = 1
} esp01s_conn_type_t;

// 函数声明
void esp01s_init(void);
esp01s_status_t esp01s_test(void);
esp01s_status_t esp01s_restart(void);
esp01s_status_t esp01s_set_mode(esp01s_wifi_mode_t mode);
esp01s_status_t esp01s_connect_ap(const char *ssid, const char *password);
esp01s_status_t esp01s_get_ip(char *ip_buffer, uint16_t buffer_size);
esp01s_status_t esp01s_tcp_connect(const char *ip, uint16_t port);
esp01s_status_t esp01s_send_data(const uint8_t *data, uint16_t length);
esp01s_status_t esp01s_close_connection(void);
void esp01s_clear_buffer(void);

#endif

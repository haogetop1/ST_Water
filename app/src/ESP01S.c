#include "esp01s.h"
#include <string.h>
#include <stdio.h>

// 接收缓冲区
static uint8_t esp01s_rx_buffer[ESP01S_RX_BUFFER_SIZE];
static uint16_t esp01s_rx_index = 0;

// 发送单个字符
static void esp01s_send_char(uint8_t ch)
{
    while(USART_GetFlagStatus(ESP01S_USART, USART_FLAG_TC) == RESET);
    USART_SendData(ESP01S_USART, ch);
}

// 发送字符串
static void esp01s_send_string(const char *str)
{
    while(*str)
    {
        esp01s_send_char(*str++);
    }
}

// 发送AT指令
static void esp01s_send_command(const char *cmd)
{
    esp01s_send_string(cmd);
    esp01s_send_string("\r\n");
}

// 等待指定字符串响应,带超时
// 返回: ESP01S_OK-找到, ESP01S_TIMEOUT-超时
static esp01s_status_t esp01s_wait_response(const char *target, uint32_t timeout_ms)
{
    uint32_t start_time = 0;  // 假设有获取系统时间的函数
    
    while(1)
    {
        // 检查超时(简化处理,实际应使用系统时钟)
        if(start_time++ > timeout_ms)
        {
            return ESP01S_TIMEOUT;
        }
        delay_ms(1);
        
        // 将缓冲区转换为字符串并查找目标字符串
        esp01s_rx_buffer[esp01s_rx_index] = '\0';
        if(strstr((char *)esp01s_rx_buffer, target) != NULL)
        {
            return ESP01S_OK;
        }
    }
}

// ESP-01S初始化
void esp01s_init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    
    // 使能时钟
    RCC_APB2PeriphClockCmd(ESP01S_GPIO_CLK, ENABLE);
    RCC_APB1PeriphClockCmd(ESP01S_USART_CLK, ENABLE);
    
    // 配置TX引脚(复用推挽输出)
    GPIO_InitStructure.GPIO_Pin = ESP01S_TX_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ESP01S_TX_GPIO_PORT, &GPIO_InitStructure);
    
    // 配置RX引脚(浮空输入)
    GPIO_InitStructure.GPIO_Pin = ESP01S_RX_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(ESP01S_RX_GPIO_PORT, &GPIO_InitStructure);
    
    // 配置串口
    USART_InitStructure.USART_BaudRate = ESP01S_USART_BAUDRATE;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(ESP01S_USART, &USART_InitStructure);
    
    // 使能接收中断
    USART_ITConfig(ESP01S_USART, USART_IT_RXNE, ENABLE);
    
    // 配置中断优先级
    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    // 使能串口
    USART_Cmd(ESP01S_USART, ENABLE);
    
    // 清空接收缓冲区
    esp01s_clear_buffer();
}

// 串口中断服务函数(需要在stm32f10x_it.c中调用)
void esp01s_usart_irq_handler(void)
{
    if(USART_GetITStatus(ESP01S_USART, USART_IT_RXNE) != RESET)
    {
        uint8_t data = USART_ReceiveData(ESP01S_USART);
        
        // 防止缓冲区溢出
        if(esp01s_rx_index < ESP01S_RX_BUFFER_SIZE - 1)
        {
            esp01s_rx_buffer[esp01s_rx_index++] = data;
        }
    }
}

// 清空接收缓冲区
void esp01s_clear_buffer(void)
{
    memset(esp01s_rx_buffer, 0, ESP01S_RX_BUFFER_SIZE);
    esp01s_rx_index = 0;
}

// 测试AT指令
esp01s_status_t esp01s_test(void)
{
    esp01s_clear_buffer();
    esp01s_send_command("AT");
    
    if(esp01s_wait_response("OK", ESP01S_TIMEOUT_SHORT) == ESP01S_OK)
    {
        return ESP01S_OK;
    }
    return ESP01S_ERROR;
}

// 重启模块
esp01s_status_t esp01s_restart(void)
{
    esp01s_clear_buffer();
    esp01s_send_command("AT+RST");
    
    delay_ms(2000);  // 等待重启完成
    
    if(esp01s_wait_response("ready", ESP01S_TIMEOUT_LONG) == ESP01S_OK)
    {
        return ESP01S_OK;
    }
    return ESP01S_ERROR;
}

// 设置WIFI模式
esp01s_status_t esp01s_set_mode(esp01s_wifi_mode_t mode)
{
    char cmd[20];
    
    esp01s_clear_buffer();
    sprintf(cmd, "AT+CWMODE=%d", mode);
    esp01s_send_command(cmd);
    
    if(esp01s_wait_response("OK", ESP01S_TIMEOUT_SHORT) == ESP01S_OK)
    {
        return ESP01S_OK;
    }
    return ESP01S_ERROR;
}

// 连接到AP(路由器)
esp01s_status_t esp01s_connect_ap(const char *ssid, const char *password)
{
    char cmd[128];
    
    esp01s_clear_buffer();
    sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"", ssid, password);
    esp01s_send_command(cmd);
    
    // 连接WIFI需要较长时间
    if(esp01s_wait_response("WIFI GOT IP", ESP01S_TIMEOUT_LONG) == ESP01S_OK)
    {
        return ESP01S_OK;
    }
    return ESP01S_ERROR;
}

// 获取IP地址
esp01s_status_t esp01s_get_ip(char *ip_buffer, uint16_t buffer_size)
{
    char *ip_start, *ip_end;
    uint16_t ip_len;
    
    esp01s_clear_buffer();
    esp01s_send_command("AT+CIFSR");
    
    delay_ms(500);
    
    // 查找IP地址(格式: +CIFSR:STAIP,"192.168.1.100")
    esp01s_rx_buffer[esp01s_rx_index] = '\0';
    ip_start = strstr((char *)esp01s_rx_buffer, "STAIP,\"");
    
    if(ip_start != NULL)
    {
        ip_start += 7;  // 跳过"STAIP,""
        ip_end = strstr(ip_start, "\"");
        
        if(ip_end != NULL)
        {
            ip_len = ip_end - ip_start;
            if(ip_len < buffer_size)
            {
                strncpy(ip_buffer, ip_start, ip_len);
                ip_buffer[ip_len] = '\0';
                return ESP01S_OK;
            }
        }
    }
    
    return ESP01S_ERROR;
}

// 建立TCP连接
esp01s_status_t esp01s_tcp_connect(const char *ip, uint16_t port)
{
    char cmd[64];
    
    esp01s_clear_buffer();
    sprintf(cmd, "AT+CIPSTART=\"TCP\",\"%s\",%d", ip, port);
    esp01s_send_command(cmd);
    
    if(esp01s_wait_response("CONNECT", ESP01S_TIMEOUT_LONG) == ESP01S_OK)
    {
        return ESP01S_OK;
    }
    return ESP01S_ERROR;
}

// 发送数据
esp01s_status_t esp01s_send_data(const uint8_t *data, uint16_t length)
{
    char cmd[32];
    uint16_t i;
    
    // 发送数据长度
    esp01s_clear_buffer();
    sprintf(cmd, "AT+CIPSEND=%d", length);
    esp01s_send_command(cmd);
    
    // 等待">"提示符
    if(esp01s_wait_response(">", ESP01S_TIMEOUT_SHORT) != ESP01S_OK)
    {
        return ESP01S_ERROR;
    }
    
    // 发送实际数据
    esp01s_clear_buffer();
    for(i = 0; i < length; i++)
    {
        esp01s_send_char(data[i]);
    }
    
    // 等待发送完成
    if(esp01s_wait_response("SEND OK", ESP01S_TIMEOUT_SHORT) == ESP01S_OK)
    {
        return ESP01S_OK;
    }
    return ESP01S_ERROR;
}

// 关闭连接
esp01s_status_t esp01s_close_connection(void)
{
    esp01s_clear_buffer();
    esp01s_send_command("AT+CIPCLOSE");
    
    if(esp01s_wait_response("CLOSED", ESP01S_TIMEOUT_SHORT) == ESP01S_OK)
    {
        return ESP01S_OK;
    }
    return ESP01S_ERROR;
}



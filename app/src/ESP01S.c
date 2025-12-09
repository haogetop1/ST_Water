/**
 * @file    esp01s.c
 * @brief   ESP-01S WiFi模块驱动实现
 * @details 使用USART2与ESP-01S通信，支持AP模式TCP服务器
 */

#include "esp01s.h"
#include "systick.h"
#include <string.h>
#include <stdio.h>

/*============================================================================*/
/*                              私有变量                                      */
/*============================================================================*/

/* 接收缓冲区 */
static char g_rx_buffer[ESP_RX_BUF_SIZE];
static volatile uint16_t g_rx_index = 0;

/* 接收完成标志（空闲中断触发）*/
static volatile uint8_t g_rx_complete = 0;

/* 连接状态 */
static esp_conn_state_t g_conn_state = ESP_CONN_NONE;

/* 客户端数据 */
static esp_client_data_t g_client_data = {0};

/*============================================================================*/
/*                              私有函数                                      */
/*============================================================================*/

/**
 * @brief  发送单个字符
 */
static void esp_send_char(char ch)
{
    while (USART_GetFlagStatus(ESP_USART, USART_FLAG_TXE) == RESET);
    USART_SendData(ESP_USART, (uint8_t)ch);
}

/**
 * @brief  发送字符串
 */
static void esp_send_string(const char *str)
{
    while (*str)
    {
        esp_send_char(*str++);
    }
}

/**
 * @brief  等待指定响应
 * @param  target: 目标字符串
 * @param  timeout_ms: 超时时间
 * @return ESP_OK=找到, ESP_TIMEOUT=超时
 */
static esp_status_t esp_wait_response(const char *target, uint32_t timeout_ms)
{
    uint32_t start_tick = get_tick();
    
    while (get_tick() - start_tick < timeout_ms)
    {
        /* 检查接收完成标志或缓冲区中是否有目标字符串 */
        if (g_rx_index > 0)
        {
            g_rx_buffer[g_rx_index] = '\0';
            if (strstr(g_rx_buffer, target) != NULL)
            {
                return ESP_OK;
            }
        }
        
        /* 简单延时，避免CPU空转 */
        delay_ms(1);
    }
    
    return ESP_TIMEOUT;
}

/**
 * @brief  解析+IPD数据
 * @note   格式: +IPD,<client_id>,<len>:<data>
 */
static void esp_parse_ipd(void)
{
    char *ipd_ptr;
    char *data_ptr;
    int client_id, data_len;
    
    /* 查找+IPD标识 */
    ipd_ptr = strstr(g_rx_buffer, "+IPD,");
    if (ipd_ptr == NULL)
    {
        return;
    }
    
    /* 解析客户端ID和数据长度 */
    if (sscanf(ipd_ptr, "+IPD,%d,%d:", &client_id, &data_len) != 2)
    {
        return;
    }
    
    /* 查找数据起始位置 */
    data_ptr = strchr(ipd_ptr, ':');
    if (data_ptr == NULL)
    {
        return;
    }
    data_ptr++;  /* 跳过冒号 */
    
    /* 复制数据 */
    g_client_data.client_id = (uint8_t)client_id;
    g_client_data.data_len = (uint8_t)data_len;
    
    if (data_len > 0 && data_len < ESP_RX_BUF_SIZE)
    {
        memcpy(g_client_data.data, data_ptr, data_len);
        g_client_data.data[data_len] = '\0';
        g_client_data.has_data = 1;
    }
}

/**
 * @brief  检查连接状态变化
 */
static void esp_check_conn_status(void)
{
    /* 检查WiFi连接 */
    if (strstr(g_rx_buffer, "+STA_CONNECTED") != NULL)
    {
        g_conn_state = ESP_CONN_WIFI;
    }
    else if (strstr(g_rx_buffer, "+STA_DISCONNECTED") != NULL)
    {
        g_conn_state = ESP_CONN_NONE;
    }
    
    /* 检查TCP连接 */
    if (strstr(g_rx_buffer, ",CONNECT") != NULL)
    {
        g_conn_state = ESP_CONN_TCP;
    }
    else if (strstr(g_rx_buffer, ",CLOSED") != NULL)
    {
        g_conn_state = ESP_CONN_WIFI;
    }
}

/*============================================================================*/
/*                              中断处理                                      */
/*============================================================================*/

/**
 * @brief  USART1中断服务函数
 */
void USART1_IRQHandler(void)
{
    uint8_t data;
    
    /* 接收中断 */
    if (USART_GetITStatus(ESP_USART, USART_IT_RXNE) != RESET)
    {
        data = (uint8_t)USART_ReceiveData(ESP_USART);
        
        /* 防止缓冲区溢出 */
        if (g_rx_index < ESP_RX_BUF_SIZE - 1)
        {
            g_rx_buffer[g_rx_index++] = (char)data;
        }
    }
    
    /* 空闲中断（一帧数据接收完成）*/
    if (USART_GetITStatus(ESP_USART, USART_IT_IDLE) != RESET)
    {
        /* 清除空闲中断标志（读SR后读DR）*/
        data = (uint8_t)ESP_USART->SR;
        data = (uint8_t)ESP_USART->DR;
        (void)data;
        
        g_rx_complete = 1;
    }
}

/*============================================================================*/
/*                              公共函数                                      */
/*============================================================================*/

/**
 * @brief  ESP-01S模块初始化
 */
void esp_init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    
    /* 使能时钟 - USART1在APB2总线上 */
    RCC_APB2PeriphClockCmd(ESP_GPIO_CLK | RCC_APB2Periph_AFIO | ESP_USART_CLK, ENABLE);
    
    /* 配置TX引脚 PA9（复用推挽输出）*/
    GPIO_InitStructure.GPIO_Pin = ESP_TX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ESP_TX_PORT, &GPIO_InitStructure);
    
    /* 配置RX引脚 PA10（浮空输入）*/
    GPIO_InitStructure.GPIO_Pin = ESP_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(ESP_RX_PORT, &GPIO_InitStructure);
    
    /* 配置IO0引脚 PA5（推挽输出，用于启动模式选择）*/
    GPIO_InitStructure.GPIO_Pin = ESP_IO0_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ESP_IO0_PORT, &GPIO_InitStructure);
    GPIO_SetBits(ESP_IO0_PORT, ESP_IO0_PIN);  /* 默认高电平（正常运行模式）*/
    
    /* 配置RST引脚 PA6（推挽输出，用于复位）*/
    GPIO_InitStructure.GPIO_Pin = ESP_RST_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ESP_RST_PORT, &GPIO_InitStructure);
    GPIO_SetBits(ESP_RST_PORT, ESP_RST_PIN);  /* 默认高电平（不复位）*/
    
    /* 配置串口参数 */
    USART_DeInit(ESP_USART);
    USART_InitStructure.USART_BaudRate = ESP_BAUDRATE;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(ESP_USART, &USART_InitStructure);
    
    /* 清除标志位 */
    USART_ClearFlag(ESP_USART, USART_FLAG_RXNE);
    USART_ClearFlag(ESP_USART, USART_FLAG_IDLE);
    
    /* 使能接收中断和空闲中断 */
    USART_ITConfig(ESP_USART, USART_IT_RXNE, ENABLE);
    USART_ITConfig(ESP_USART, USART_IT_IDLE, ENABLE);
    
    /* 配置中断优先级 */
    NVIC_InitStructure.NVIC_IRQChannel = ESP_USART_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    /* 使能串口 */
    USART_Cmd(ESP_USART, ENABLE);
    
    /* 初始化变量 */
    esp_clear_buffer();
    g_conn_state = ESP_CONN_NONE;
    memset(&g_client_data, 0, sizeof(g_client_data));
}

/**
 * @brief  发送AT指令并等待响应
 */
esp_status_t esp_send_cmd(const char *cmd, const char *ack, uint32_t timeout_ms)
{
    uint8_t retry = 3;
    
    while (retry--)
    {
        esp_clear_buffer();
        esp_send_string(cmd);
        esp_send_string("\r\n");
        
        if (esp_wait_response(ack, timeout_ms) == ESP_OK)
        {
            return ESP_OK;
        }
        
        delay_ms(100);
    }
    
    return ESP_TIMEOUT;
}

/**
 * @brief  配置AP模式并启动TCP服务器
 */
esp_status_t esp_start_ap_server(void)
{
    char cmd_buf[128];
    
    /* 测试AT指令 */
    if (esp_send_cmd("AT", "OK", ESP_TIMEOUT_SHORT) != ESP_OK)
    {
        return ESP_ERROR;
    }
    
    /* 设置AP模式 */
    if (esp_send_cmd("AT+CWMODE=2", "OK", ESP_TIMEOUT_SHORT) != ESP_OK)
    {
        return ESP_ERROR;
    }
    
    /* 配置AP参数 */
    sprintf(cmd_buf, "AT+CWSAP=\"%s\",\"%s\",11,4", ESP_AP_SSID, ESP_AP_PASSWORD);
    if (esp_send_cmd(cmd_buf, "OK", ESP_TIMEOUT_SHORT) != ESP_OK)
    {
        return ESP_ERROR;
    }
    
    /* 复位模块使配置生效 */
    if (esp_send_cmd("AT+RST", "ready", ESP_TIMEOUT_MEDIUM) != ESP_OK)
    {
        /* 复位后可能需要等待 */
        delay_ms(2000);
    }
    
    /* 开启多连接模式 */
    if (esp_send_cmd("AT+CIPMUX=1", "OK", ESP_TIMEOUT_SHORT) != ESP_OK)
    {
        return ESP_ERROR;
    }
    
    /* 启动TCP服务器 */
    sprintf(cmd_buf, "AT+CIPSERVER=1,%d", ESP_AP_PORT);
    if (esp_send_cmd(cmd_buf, "OK", ESP_TIMEOUT_SHORT) != ESP_OK)
    {
        return ESP_ERROR;
    }
    
    return ESP_OK;
}

/**
 * @brief  ESP模块轮询处理
 */
void esp_poll(void)
{
    /* 检查是否有数据接收完成 */
    if (g_rx_complete)
    {
        g_rx_complete = 0;
        g_rx_buffer[g_rx_index] = '\0';
        
        /* 检查+IPD数据 */
        if (strstr(g_rx_buffer, "+IPD,") != NULL)
        {
            esp_parse_ipd();
        }
        
        /* 检查连接状态 */
        esp_check_conn_status();
        
        /* 清空缓冲区准备下次接收 */
        esp_clear_buffer();
    }
}

/**
 * @brief  检查是否有客户端数据
 */
uint8_t esp_get_client_data(esp_client_data_t *client_data)
{
    if (g_client_data.has_data)
    {
        /* 复制数据 */
        client_data->client_id = g_client_data.client_id;
        client_data->data_len = g_client_data.data_len;
        memcpy(client_data->data, g_client_data.data, g_client_data.data_len + 1);
        client_data->has_data = 1;
        
        /* 清除标志 */
        g_client_data.has_data = 0;
        
        return 1;
    }
    
    return 0;
}

/**
 * @brief  向客户端发送数据
 */
esp_status_t esp_send_to_client(uint8_t client_id, const char *data)
{
    char cmd_buf[32];
    uint16_t data_len = strlen(data);
    
    /* 发送AT+CIPSEND指令 */
    sprintf(cmd_buf, "AT+CIPSEND=%d,%d", client_id, data_len);
    esp_clear_buffer();
    esp_send_string(cmd_buf);
    esp_send_string("\r\n");
    
    /* 等待">"提示符 */
    if (esp_wait_response(">", ESP_TIMEOUT_SHORT) != ESP_OK)
    {
        return ESP_ERROR;
    }
    
    /* 发送实际数据 */
    esp_clear_buffer();
    esp_send_string(data);
    
    /* 等待发送完成 */
    if (esp_wait_response("SEND OK", ESP_TIMEOUT_SHORT) != ESP_OK)
    {
        return ESP_ERROR;
    }
    
    return ESP_OK;
}

/**
 * @brief  获取当前连接状态
 */
esp_conn_state_t esp_get_conn_state(void)
{
    return g_conn_state;
}

/**
 * @brief  清空接收缓冲区
 */
void esp_clear_buffer(void)
{
    memset(g_rx_buffer, 0, ESP_RX_BUF_SIZE);
    g_rx_index = 0;
    g_rx_complete = 0;
}

/**
 * @brief  获取接收缓冲区内容
 */
const char* esp_get_buffer(void)
{
    g_rx_buffer[g_rx_index] = '\0';
    return g_rx_buffer;
}

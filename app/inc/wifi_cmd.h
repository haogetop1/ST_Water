/**
 * @file    wifi_cmd.h
 * @brief   WiFi命令解析模块头文件
 * @details 实现手机端WiFi远程控制命令的解析和响应
 */

#ifndef __WIFI_CMD_H__
#define __WIFI_CMD_H__

#if defined(__cplusplus)
extern "C" {
#endif

#include "stm32f10x.h"

/**
 * @brief  WiFi命令模块初始化
 */
void wifi_cmd_init(void);

/**
 * @brief  启动WiFi AP服务器
 * @return 1=成功, 0=失败
 */
uint8_t wifi_cmd_start_server(void);

/**
 * @brief  WiFi命令轮询处理（主循环调用）
 * @note   非阻塞式，处理接收到的WiFi命令
 */
void wifi_cmd_poll(void);

/**
 * @brief  发送状态数据到客户端
 * @param  client_id: 客户端ID
 */
void wifi_cmd_send_status(uint8_t client_id);

#if defined(__cplusplus)
}
#endif

#endif /* __WIFI_CMD_H__ */

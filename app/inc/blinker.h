/**
 * @file    blinker.h
 * @brief   Blinker物联网平台通信模块头文件
 * @details 实现与Blinker云平台的通信，支持远程控制
 *
 * 功能说明：
 * 1. 连接家庭WiFi并接入Blinker云平台
 * 2. 处理App下发的控制命令
 * 3. 定时上报设备状态到云端
 *
 * 使用方法：
 * 1. 调用 blinker_init() 初始化模块
 * 2. 在主循环中调用 blinker_poll() 处理通信
 */

#ifndef __BLINKER_H__
#define __BLINKER_H__

#if defined(__cplusplus)
extern "C" {
#endif

#include "blinker_config.h"
#include "stm32f10x.h"


/*============================================================================*/
/*                              类型定义                                      */
/*============================================================================*/

/**
 * @brief  Blinker连接状态
 */
typedef enum {
  BLINKER_STATE_IDLE = 0,         /* 空闲状态 */
  BLINKER_STATE_WIFI_CONNECTING,  /* 正在连接WiFi */
  BLINKER_STATE_WIFI_CONNECTED,   /* WiFi已连接 */
  BLINKER_STATE_CLOUD_CONNECTING, /* 正在连接云平台 */
  BLINKER_STATE_CLOUD_CONNECTED,  /* 云平台已连接（在线）*/
  BLINKER_STATE_ERROR             /* 错误状态 */
} blinker_state_t;

/**
 * @brief  Blinker命令类型
 */
typedef enum {
  BLINKER_CMD_NONE = 0, /* 无命令 */
  BLINKER_CMD_BUTTON,   /* 按钮事件 */
  BLINKER_CMD_SLIDER,   /* 滑块事件 */
  BLINKER_CMD_QUERY,    /* 状态查询 */
  BLINKER_CMD_HEARTBEAT /* 心跳 */
} blinker_cmd_type_t;

/**
 * @brief  Blinker命令数据结构
 */
typedef struct {
  blinker_cmd_type_t type; /* 命令类型 */
  char key[32];            /* 组件ID */
  char value[64];          /* 命令值 */
} blinker_cmd_t;

/*============================================================================*/
/*                              函数声明                                      */
/*============================================================================*/

/**
 * @brief  Blinker模块初始化
 * @note   初始化ESP01S并连接WiFi和云平台
 */
void blinker_init(void);

/**
 * @brief  Blinker轮询处理（主循环调用）
 * @note   处理云端命令和状态上报
 */
void blinker_poll(void);

/**
 * @brief  获取Blinker连接状态
 * @return 当前连接状态
 */
blinker_state_t blinker_get_state(void);

/**
 * @brief  检查是否已连接云平台
 * @return 1=已连接, 0=未连接
 */
uint8_t blinker_is_connected(void);

/**
 * @brief  发送数据到云端
 * @param  key: 组件ID
 * @param  value: 数据值（字符串）
 */
void blinker_send_data(const char *key, const char *value);

/**
 * @brief  发送数值到云端
 * @param  key: 组件ID
 * @param  value: 数值
 */
void blinker_send_number(const char *key, int value);

/**
 * @brief  发送状态文本到云端
 * @param  key: 组件ID
 * @param  text: 状态文本
 * @param  state: 状态值（"on"/"off"）
 */
void blinker_send_state(const char *key, const char *text, const char *state);

/**
 * @brief  上报所有设备状态
 * @note   将温湿度、阈值、模式等信息发送到云端
 */
void blinker_report_status(void);

#if defined(__cplusplus)
}
#endif

#endif /* __BLINKER_H__ */

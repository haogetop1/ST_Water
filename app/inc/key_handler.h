/**
 * @file    key_handler.h
 * @brief   按键处理模块头文件
 * @details 实现按键功能逻辑，包括参数调节和模式切换
 */

#ifndef __KEY_HANDLER_H__
#define __KEY_HANDLER_H__

#if defined(__cplusplus)
extern "C" {
#endif

#include "app_config.h"
#include "stm32f10x.h"

/**
 * @brief  按键处理模块初始化
 */
void key_handler_init(void);

/**
 * @brief  按键处理轮询（主循环调用）
 * @note   非阻塞式，处理按键事件
 */
void key_handler_poll(void);

/**
 * @brief  获取当前调节项目
 * @return 当前调节项目枚举值
 */
adjust_item_t key_handler_get_adjust_item(void);

/**
 * @brief  检查是否处于调节模式
 * @return 1=调节模式, 0=正常显示
 */
uint8_t key_handler_is_adjusting(void);

/**
 * @brief  WiFi选择调节项目（模拟KEY1/PB5）
 */
void key_handler_wifi_select(void);

/**
 * @brief  WiFi增加当前调节项的值（模拟KEY2/PB4）
 */
void key_handler_wifi_add(void);

/**
 * @brief  WiFi减少当前调节项的值（模拟KEY3/PB3）
 */
void key_handler_wifi_sub(void);

/**
 * @brief  WiFi切换模式/确认退出（模拟KEY4/PA15）
 */
void key_handler_wifi_mode(void);

#if defined(__cplusplus)
}
#endif

#endif /* __KEY_HANDLER_H__ */

/**
 * @file    display.h
 * @brief   显示模块头文件
 * @details 实现OLED界面显示，包括温湿度、阈值、定时和状态显示
 */

#ifndef __DISPLAY_H__
#define __DISPLAY_H__

#if defined(__cplusplus)
extern "C" {
#endif

#include "stm32f10x.h"

/* 显示刷新周期（毫秒）*/
#define DISPLAY_REFRESH_PERIOD  200

/**
 * @brief  显示模块初始化
 */
void display_init(void);

/**
 * @brief  显示轮询处理（主循环调用）
 * @note   非阻塞式，周期性刷新显示
 */
void display_poll(void);

/**
 * @brief  强制刷新显示
 */
void display_refresh(void);

#if defined(__cplusplus)
}
#endif

#endif /* __DISPLAY_H__ */

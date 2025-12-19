/**
 * @file    watchdog.h
 * @brief   看门狗模块头文件
 * @details 使用IWDG独立看门狗，程序异常时自动复位
 */

#ifndef __WATCHDOG_H__
#define __WATCHDOG_H__

#if defined(__cplusplus)
extern "C" {
#endif

#include "stm32f10x.h"

/*============================================================================*/
/*                              宏定义                                        */
/*============================================================================*/

/*
 * 看门狗超时时间配置
 * IWDG时钟源: LSI约40kHz
 * 超时时间 = (预分频值 * 重装载值) / LSI_FREQ
 * 配置: 预分频256, 重装载值312 -> 超时约2秒
 */
#define IWDG_TIMEOUT_MS 2000 /* 超时时间（毫秒）*/

/*============================================================================*/
/*                              函数声明                                      */
/*============================================================================*/

/**
 * @brief  看门狗初始化
 * @note   初始化IWDG，超时时间约2秒
 */
void watchdog_init(void);

/**
 * @brief  喂狗（重装载计数器）
 * @note   需要在主循环中定期调用，防止看门狗超时复位
 */
void watchdog_feed(void);

/**
 * @brief  检查是否由看门狗复位引起的启动
 * @return 1=看门狗复位, 0=其他原因复位
 */
uint8_t watchdog_is_reset_source(void);

#if defined(__cplusplus)
}
#endif

#endif /* __WATCHDOG_H__ */

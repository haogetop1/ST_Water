/**
 * @file    watering_timer.h
 * @brief   定时浇水模块头文件
 * @details 实现定时浇水功能，倒计时管理
 */

#ifndef __WATERING_TIMER_H__
#define __WATERING_TIMER_H__

#if defined(__cplusplus)
extern "C" {
#endif

#include "stm32f10x.h"

/* 定时器状态 */
typedef enum {
    TIMER_STOPPED = 0,      /* 定时器停止 */
    TIMER_RUNNING,          /* 定时器运行中 */
    TIMER_TRIGGERED         /* 定时器已触发 */
} timer_state_t;

/* 定时器信息结构体 */
typedef struct {
    timer_state_t state;        /* 定时器状态 */
    uint16_t total_minutes;     /* 总定时时间（分钟） */
    uint16_t remain_minutes;    /* 剩余分钟 */
    uint8_t remain_seconds;     /* 剩余秒数 */
} timer_info_t;

/**
 * @brief  定时浇水模块初始化
 */
void watering_timer_init(void);

/**
 * @brief  定时器轮询处理（主循环调用）
 * @note   非阻塞式，每秒更新一次倒计时
 */
void watering_timer_poll(void);

/**
 * @brief  启动定时器
 * @param  minutes: 定时时间（分钟）
 */
void watering_timer_start(uint16_t minutes);

/**
 * @brief  停止定时器
 */
void watering_timer_stop(void);

/**
 * @brief  重置定时器（使用配置中的时间重新开始）
 */
void watering_timer_reset(void);

/**
 * @brief  获取定时器信息
 * @return 定时器信息结构体指针
 */
timer_info_t* watering_timer_get_info(void);

/**
 * @brief  检查定时器是否运行中
 * @return 1=运行中, 0=停止
 */
uint8_t watering_timer_is_running(void);

#if defined(__cplusplus)
}
#endif

#endif /* __WATERING_TIMER_H__ */

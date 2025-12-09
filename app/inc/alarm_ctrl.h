/**
 * @file    alarm_ctrl.h
 * @brief   报警控制模块头文件
 * @details 实现温湿度报警逻辑，控制电机和蜂鸣器
 */

#ifndef __ALARM_CTRL_H__
#define __ALARM_CTRL_H__

#if defined(__cplusplus)
extern "C" {
#endif

#include "stm32f10x.h"

/* 报警状态 */
typedef enum {
    ALARM_OFF = 0,      /* 报警关闭（正常状态） */
    ALARM_TEMP_HIGH,    /* 温度过高报警 */
    ALARM_HUMI_LOW,     /* 湿度过低报警 */
    ALARM_TIMER,        /* 定时触发 */
    ALARM_MANUAL        /* 手动启动 */
} alarm_state_t;

/* 报警原因结构体 */
typedef struct {
    alarm_state_t state;        /* 当前报警状态 */
    uint8_t motor_running;      /* 电机运行标志 */
    uint8_t beep_active;        /* 蜂鸣器激活标志 */
    uint32_t start_tick;        /* 报警开始时间 */
} alarm_info_t;

/**
 * @brief  报警控制模块初始化
 */
void alarm_init(void);

/**
 * @brief  报警控制轮询处理（主循环调用）
 * @note   根据传感器数据和配置自动控制报警
 */
void alarm_poll(void);

/**
 * @brief  手动启动报警（电机+蜂鸣器）
 */
void alarm_manual_start(void);

/**
 * @brief  手动停止报警
 */
void alarm_manual_stop(void);

/**
 * @brief  定时触发报警
 */
void alarm_timer_trigger(void);

/**
 * @brief  获取报警信息
 * @return 报警信息结构体指针
 */
alarm_info_t* alarm_get_info(void);

/**
 * @brief  检查是否正在报警
 * @return 1=正在报警, 0=未报警
 */
uint8_t alarm_is_active(void);

#if defined(__cplusplus)
}
#endif

#endif /* __ALARM_CTRL_H__ */

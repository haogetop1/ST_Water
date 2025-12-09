/**
 * @file    watering_timer.c
 * @brief   定时浇水模块实现
 * @details 实现定时浇水功能，倒计时管理
 */

#include "watering_timer.h"
#include "alarm_ctrl.h"
#include "app_config.h"
#include "sensor_manager.h"
#include "systick.h"

/* 定时器信息 */
static timer_info_t g_timer_info = {0};

/* 上次秒更新时间 */
static uint32_t g_last_second_tick = 0;

/**
 * @brief  定时浇水模块初始化
 */
void watering_timer_init(void)
{
    g_timer_info.state = TIMER_STOPPED;
    g_timer_info.total_minutes = 0;
    g_timer_info.remain_minutes = 0;
    g_timer_info.remain_seconds = 0;
    g_last_second_tick = 0;
}

/**
 * @brief  定时器轮询处理（主循环调用）
 * @note   非阻塞式，每秒更新一次倒计时
 */
void watering_timer_poll(void)
{
    uint32_t current_tick = get_tick();
    system_config_t *config;
    sensor_data_t *sensor;
    
    /* 只在定时器运行时处理 */
    if (g_timer_info.state != TIMER_RUNNING)
    {
        return;
    }
    
    /* 每秒更新一次 */
    if (current_tick - g_last_second_tick < 1000)
    {
        return;
    }
    g_last_second_tick = current_tick;
    
    /* 倒计时处理 */
    if (g_timer_info.remain_seconds > 0)
    {
        g_timer_info.remain_seconds--;
    }
    else
    {
        if (g_timer_info.remain_minutes > 0)
        {
            g_timer_info.remain_minutes--;
            g_timer_info.remain_seconds = 59;
        }
        else
        {
            /* 倒计时结束，触发浇水 */
            g_timer_info.state = TIMER_TRIGGERED;
            
            /* 触发报警（启动电机和蜂鸣器） */
            alarm_timer_trigger();
            
            /* 获取配置，检查是否需要自动重启定时器 */
            config = config_get();
            sensor = sensor_get_data();
            
            /* 如果湿度已经足够，停止定时器 */
            if (sensor->valid && sensor->humidity >= config->humi_high)
            {
                g_timer_info.state = TIMER_STOPPED;
            }
            else
            {
                /* 重新开始倒计时 */
                if (config->timer_enabled)
                {
                    g_timer_info.total_minutes = config->timer_minutes;
                    g_timer_info.remain_minutes = config->timer_minutes;
                    g_timer_info.remain_seconds = 0;
                    g_timer_info.state = TIMER_RUNNING;
                }
                else
                {
                    g_timer_info.state = TIMER_STOPPED;
                }
            }
        }
    }
}

/**
 * @brief  启动定时器
 * @param  minutes: 定时时间（分钟）
 */
void watering_timer_start(uint16_t minutes)
{
    if (minutes > 0)
    {
        g_timer_info.total_minutes = minutes;
        g_timer_info.remain_minutes = minutes;
        g_timer_info.remain_seconds = 0;
        g_timer_info.state = TIMER_RUNNING;
        g_last_second_tick = get_tick();
    }
}

/**
 * @brief  停止定时器
 */
void watering_timer_stop(void)
{
    g_timer_info.state = TIMER_STOPPED;
}

/**
 * @brief  重置定时器（使用配置中的时间重新开始）
 */
void watering_timer_reset(void)
{
    system_config_t *config = config_get();
    
    if (config->timer_enabled)
    {
        watering_timer_start(config->timer_minutes);
    }
    else
    {
        watering_timer_stop();
    }
}

/**
 * @brief  获取定时器信息
 * @return 定时器信息结构体指针
 */
timer_info_t* watering_timer_get_info(void)
{
    return &g_timer_info;
}

/**
 * @brief  检查定时器是否运行中
 * @return 1=运行中, 0=停止
 */
uint8_t watering_timer_is_running(void)
{
    return (g_timer_info.state == TIMER_RUNNING) ? 1 : 0;
}

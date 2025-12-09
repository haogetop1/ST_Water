/**
 * @file    alarm_ctrl.c
 * @brief   报警控制模块实现
 * @details 实现温湿度报警逻辑，控制电机和蜂鸣器
 * 
 * 报警逻辑：
 * 1. 温度高于上限 → 启动电机+蜂鸣器
 * 2. 湿度低于下限 → 启动电机+蜂鸣器
 * 3. 湿度高于上限 → 关闭电机+蜂鸣器
 * 4. 定时触发 → 启动电机+蜂鸣器
 * 5. 手动控制优先级最高
 */

#include "alarm_ctrl.h"
#include "motor.h"
#include "beep.h"
#include "sensor_manager.h"
#include "app_config.h"
#include "systick.h"

/* 报警信息 */
static alarm_info_t g_alarm_info = {0};

/* 报警检查周期（毫秒）*/
#define ALARM_CHECK_PERIOD  500

/* 上次检查时间 */
static uint32_t g_last_check_tick = 0;

/**
 * @brief  启动报警输出
 * @param  state: 报警原因
 */
static void alarm_output_start(alarm_state_t state)
{
    g_alarm_info.state = state;
    g_alarm_info.motor_running = 1;
    g_alarm_info.beep_active = 1;
    g_alarm_info.start_tick = get_tick();
    
    motor_set(MOTOR_STATE_ON);
    beep_set(beep_state_on);
}

/**
 * @brief  停止报警输出
 */
static void alarm_output_stop(void)
{
    g_alarm_info.state = ALARM_OFF;
    g_alarm_info.motor_running = 0;
    g_alarm_info.beep_active = 0;
    
    motor_set(MOTOR_STATE_OFF);
    beep_set(beep_state_off);
}

/**
 * @brief  报警控制模块初始化
 */
void alarm_init(void)
{
    /* 初始化电机 */
    motor_init();
    
    /* 蜂鸣器已在其他地方初始化 */
    
    /* 初始化报警信息 */
    g_alarm_info.state = ALARM_OFF;
    g_alarm_info.motor_running = 0;
    g_alarm_info.beep_active = 0;
    g_alarm_info.start_tick = 0;
    
    g_last_check_tick = 0;
}

/**
 * @brief  报警控制轮询处理（主循环调用）
 * @note   根据传感器数据和配置自动控制报警
 */
void alarm_poll(void)
{
    uint32_t current_tick = get_tick();
    sensor_data_t *sensor;
    system_config_t *config;
    
    /* 周期性检查 */
    if (current_tick - g_last_check_tick < ALARM_CHECK_PERIOD)
    {
        return;
    }
    g_last_check_tick = current_tick;
    
    /* 获取配置和传感器数据 */
    config = config_get();
    sensor = sensor_get_data();
    
    /* 手动模式不自动控制 */
    if (config->work_mode == MODE_MANUAL)
    {
        return;
    }
    
    /* 检查传感器数据有效性 */
    if (!sensor->valid)
    {
        return;
    }
    
    /* 自动模式或定时模式下的报警检查 */
    if (config->work_mode == MODE_AUTO || config->work_mode == MODE_TIMER)
    {
        /* 优先检查湿度上限（停止条件） */
        if (sensor->humidity >= config->humi_high)
        {
            /* 湿度达到上限，停止报警 */
            if (g_alarm_info.state != ALARM_OFF)
            {
                alarm_output_stop();
            }
            return;
        }
        
        /* 检查温度是否过高 */
        if (sensor->temperature > config->temp_high)
        {
            if (g_alarm_info.state == ALARM_OFF)
            {
                alarm_output_start(ALARM_TEMP_HIGH);
            }
            return;
        }
        
        /* 检查湿度是否过低 */
        if (sensor->humidity < config->humi_low)
        {
            if (g_alarm_info.state == ALARM_OFF)
            {
                alarm_output_start(ALARM_HUMI_LOW);
            }
            return;
        }
    }
}

/**
 * @brief  手动启动报警（电机+蜂鸣器）
 */
void alarm_manual_start(void)
{
    alarm_output_start(ALARM_MANUAL);
}

/**
 * @brief  手动停止报警
 */
void alarm_manual_stop(void)
{
    alarm_output_stop();
}

/**
 * @brief  定时触发报警
 */
void alarm_timer_trigger(void)
{
    /* 定时触发，启动电机和蜂鸣器 */
    alarm_output_start(ALARM_TIMER);
}

/**
 * @brief  获取报警信息
 * @return 报警信息结构体指针
 */
alarm_info_t* alarm_get_info(void)
{
    return &g_alarm_info;
}

/**
 * @brief  检查是否正在报警
 * @return 1=正在报警, 0=未报警
 */
uint8_t alarm_is_active(void)
{
    return (g_alarm_info.state != ALARM_OFF) ? 1 : 0;
}

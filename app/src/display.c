/**
 * @file    display.c
 * @brief   显示模块实现
 * @details 实现OLED界面显示，包括温湿度、阈值、定时和状态显示
 * 
 * 显示布局（128x64 OLED, 4行显示）:
 * 行1: T:25C H:65%        (当前温湿度)
 * 行2: TH:35 HL:30-80     (温度上限/湿度下限-上限)
 * 行3: Timer: 59:30       (定时倒计时)
 * 行4: Mode:AUTO  RUN     (模式和运行状态)
 */

#include "display.h"
#include "OLED.h"
#include "sensor_manager.h"
#include "app_config.h"
#include "alarm_ctrl.h"
#include "watering_timer.h"
#include "key_handler.h"
#include "systick.h"
#include <stdio.h>

/* 上次刷新时间 */
static uint32_t g_last_refresh_tick = 0;

/* 强制刷新标志 */
static uint8_t g_force_refresh = 1;

/**
 * @brief  显示模块初始化
 */
void display_init(void)
{
    /* OLED已在其他地方初始化 */
    OLED_Clear();
    g_last_refresh_tick = 0;
    g_force_refresh = 1;
}

/**
 * @brief  显示第一行：当前温湿度
 */
static void display_line1(void)
{
    sensor_data_t *sensor = sensor_get_data();
    char buf[17] = {0};
    
    if (sensor->valid)
    {
        sprintf(buf, "T:%2dC H:%2d%%    ", 
                sensor->temperature, sensor->humidity);
    }
    else
    {
        sprintf(buf, "T:--C H:--%% ERR");
    }
    
    OLED_ShowString(1, 1, buf);
}

/**
 * @brief  显示第二行：阈值设置
 */
static void display_line2(void)
{
    system_config_t *config = config_get();
    adjust_item_t adj = key_handler_get_adjust_item();
    char buf[17] = {0};
    
    /* 根据当前调节项目，闪烁显示对应值 */
    /* 简化处理：用方括号标记当前调节项 */
    switch (adj)
    {
        case ADJUST_TEMP_HIGH:
            sprintf(buf, "TH[%2d]HL:%2d-%2d", 
                    config->temp_high, config->humi_low, config->humi_high);
            break;
            
        case ADJUST_HUMI_LOW:
            sprintf(buf, "TH:%2d HL[%2d]%2d", 
                    config->temp_high, config->humi_low, config->humi_high);
            break;
            
        case ADJUST_HUMI_HIGH:
            sprintf(buf, "TH:%2d HL:%2d[%2d]", 
                    config->temp_high, config->humi_low, config->humi_high);
            break;
            
        case ADJUST_TEMP_LOW:
            sprintf(buf, "TL[%2d]HH:%2d   ", 
                    config->temp_low, config->humi_high);
            break;
            
        default:
            sprintf(buf, "TH:%2d HL:%2d-%2d", 
                    config->temp_high, config->humi_low, config->humi_high);
            break;
    }
    
    OLED_ShowString(2, 1, buf);
}

/**
 * @brief  显示第三行：定时信息
 */
static void display_line3(void)
{
    system_config_t *config = config_get();
    timer_info_t *timer = watering_timer_get_info();
    adjust_item_t adj = key_handler_get_adjust_item();
    char buf[17] = {0};
    
    if (adj == ADJUST_TIMER)
    {
        /* 调节定时时间 */
        sprintf(buf, "Set:[%3d]min   ", config->timer_minutes);
    }
    else if (config->timer_enabled && timer->state == TIMER_RUNNING)
    {
        /* 显示倒计时 */
        sprintf(buf, "Timer:%3d:%02d   ", 
                timer->remain_minutes, timer->remain_seconds);
    }
    else if (config->timer_enabled)
    {
        sprintf(buf, "Timer:%3dmin   ", config->timer_minutes);
    }
    else
    {
        sprintf(buf, "Timer: OFF     ");
    }
    
    OLED_ShowString(3, 1, buf);
}

/**
 * @brief  显示第四行：模式和状态
 */
static void display_line4(void)
{
    system_config_t *config = config_get();
    alarm_info_t *alarm = alarm_get_info();
    char buf[17] = {0};
    const char *mode_str;
    const char *state_str;
    
    /* 模式字符串 */
    switch (config->work_mode)
    {
        case MODE_AUTO:
            mode_str = "AUTO";
            break;
        case MODE_MANUAL:
            mode_str = "MANU";
            break;
        case MODE_TIMER:
            mode_str = "TIME";
            break;
        default:
            mode_str = "----";
            break;
    }
    
    /* 状态字符串 */
    if (alarm->motor_running)
    {
        state_str = "RUN ";
    }
    else
    {
        state_str = "IDLE";
    }
    
    sprintf(buf, "Mode:%s  %s  ", mode_str, state_str);
    
    OLED_ShowString(4, 1, buf);
}

/**
 * @brief  显示轮询处理（主循环调用）
 * @note   非阻塞式，周期性刷新显示
 */
void display_poll(void)
{
    uint32_t current_tick = get_tick();
    
    /* 周期性刷新或强制刷新 */
    if (!g_force_refresh && 
        (current_tick - g_last_refresh_tick < DISPLAY_REFRESH_PERIOD))
    {
        return;
    }
    
    g_last_refresh_tick = current_tick;
    g_force_refresh = 0;
    
    /* 刷新各行显示 */
    display_line1();
    display_line2();
    display_line3();
    display_line4();
}

/**
 * @brief  强制刷新显示
 */
void display_refresh(void)
{
    g_force_refresh = 1;
}

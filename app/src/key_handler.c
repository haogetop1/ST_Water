/**
 * @file    key_handler.c
 * @brief   按键处理模块实现
 * @details 实现按键功能逻辑，包括参数调节和模式切换
 * 
 * 按键功能定义：
 * KEY1 (PB5): 选择调节项目（循环切换）
 * KEY2 (PB4): 增加当前调节值
 * KEY3 (PB3): 减少当前调节值
 * KEY4 (PA15): 切换工作模式 / 确认退出调节
 */

#include "key_handler.h"
#include "button.h"
#include "app_config.h"
#include "alarm_ctrl.h"
#include "watering_timer.h"
#include "systick.h"

/* 当前调节项目 */
static adjust_item_t g_current_adjust = ADJUST_NONE;

/* 调节模式超时时间（毫秒）*/
#define ADJUST_TIMEOUT      10000   /* 10秒无操作自动退出调节模式 */

/* 上次按键时间 */
static uint32_t g_last_key_tick = 0;

/**
 * @brief  按键处理模块初始化
 */
void key_handler_init(void)
{
    /* 按键硬件初始化已在button.c中完成 */
    g_current_adjust = ADJUST_NONE;
    g_last_key_tick = 0;
}

/**
 * @brief  处理KEY1按键 - 选择调节项目
 */
static void handle_key1(void)
{
    g_last_key_tick = get_tick();
    
    /* 循环切换调节项目 */
    g_current_adjust++;
    if (g_current_adjust >= ADJUST_MAX)
    {
        g_current_adjust = ADJUST_NONE;  /* 回到正常显示 */
    }
}

/**
 * @brief  处理KEY2按键 - 增加数值
 */
static void handle_key2(void)
{
    system_config_t *config;
    
    g_last_key_tick = get_tick();
    
    if (g_current_adjust != ADJUST_NONE)
    {
        /* 调节模式下增加数值 */
        config_adjust_increase(g_current_adjust);
    }
    else
    {
        /* 正常模式下：手动模式可以启动/停止电机 */
        config = config_get();
        if (config->work_mode == MODE_MANUAL)
        {
            if (!alarm_is_active())
            {
                alarm_manual_start();
            }
        }
    }
}

/**
 * @brief  处理KEY3按键 - 减少数值
 */
static void handle_key3(void)
{
    system_config_t *config;
    
    g_last_key_tick = get_tick();
    
    if (g_current_adjust != ADJUST_NONE)
    {
        /* 调节模式下减少数值 */
        config_adjust_decrease(g_current_adjust);
    }
    else
    {
        /* 正常模式下：手动模式可以停止电机 */
        config = config_get();
        if (config->work_mode == MODE_MANUAL)
        {
            if (alarm_is_active())
            {
                alarm_manual_stop();
            }
        }
    }
}

/**
 * @brief  处理KEY4按键 - 切换模式
 */
static void handle_key4(void)
{
    system_config_t *config;
    
    g_last_key_tick = get_tick();
    
    if (g_current_adjust != ADJUST_NONE)
    {
        /* 调节模式下按KEY4确认并退出 */
        g_current_adjust = ADJUST_NONE;
    }
    else
    {
        /* 正常模式下切换工作模式 */
        config = config_get();
        
        switch (config->work_mode)
        {
            case MODE_AUTO:
                config_set_work_mode(MODE_MANUAL);
                break;
                
            case MODE_MANUAL:
                config_set_work_mode(MODE_TIMER);
                /* 切换到定时模式时启动定时器 */
                config_set_timer_enabled(1);
                watering_timer_reset();
                break;
                
            case MODE_TIMER:
                config_set_work_mode(MODE_AUTO);
                config_set_timer_enabled(0);
                watering_timer_stop();
                break;
                
            default:
                config_set_work_mode(MODE_AUTO);
                break;
        }
    }
}

/**
 * @brief  按键处理轮询（主循环调用）
 * @note   非阻塞式，处理按键事件
 */
void key_handler_poll(void)
{
    Key_Type key;
    uint32_t current_tick = get_tick();
    
    /* 调节模式超时检查 */
    if (g_current_adjust != ADJUST_NONE)
    {
        if (current_tick - g_last_key_tick > ADJUST_TIMEOUT)
        {
            /* 超时自动退出调节模式 */
            g_current_adjust = ADJUST_NONE;
        }
    }
    
    /* 扫描按键 */
    key = Button_Scan();
    
    switch (key)
    {
        case KEY_PB5:   /* KEY1 - 选择调节项目 */
            handle_key1();
            break;
            
        case KEY_PB4:   /* KEY2 - 增加数值 */
            handle_key2();
            break;
            
        case KEY_PB3:   /* KEY3 - 减少数值 */
            handle_key3();
            break;
            
        case KEY_PA15:  /* KEY4 - 切换模式 */
            handle_key4();
            break;
            
        default:
            break;
    }
}

/**
 * @brief  获取当前调节项目
 * @return 当前调节项目枚举值
 */
adjust_item_t key_handler_get_adjust_item(void)
{
    return g_current_adjust;
}

/**
 * @brief  检查是否处于调节模式
 * @return 1=调节模式, 0=正常显示
 */
uint8_t key_handler_is_adjusting(void)
{
    return (g_current_adjust != ADJUST_NONE) ? 1 : 0;
}

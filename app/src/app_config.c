/**
 * @file    app_config.c
 * @brief   系统配置管理实现
 * @details 提供系统阈值参数的读写接口
 */

#include "app_config.h"

/* 系统配置全局变量 */
static system_config_t g_config;

/**
 * @brief  初始化系统配置
 * @note   加载默认配置参数
 */
void config_init(void)
{
    g_config.temp_high = DEFAULT_TEMP_HIGH;
    g_config.temp_low = DEFAULT_TEMP_LOW;
    g_config.humi_high = DEFAULT_HUMI_HIGH;
    g_config.humi_low = DEFAULT_HUMI_LOW;
    g_config.timer_minutes = DEFAULT_TIMER_MINUTES;
    g_config.timer_enabled = 0;         /* 默认关闭定时 */
    g_config.work_mode = MODE_AUTO;     /* 默认自动模式 */
}

/**
 * @brief  获取系统配置指针
 * @return 配置结构体指针
 */
system_config_t* config_get(void)
{
    return &g_config;
}

/**
 * @brief  设置温度上限
 * @param  value: 温度值 (0-50)
 */
void config_set_temp_high(uint8_t value)
{
    if (value >= TEMP_MIN && value <= TEMP_MAX)
    {
        /* 确保上限大于下限 */
        if (value > g_config.temp_low)
        {
            g_config.temp_high = value;
        }
    }
}

/**
 * @brief  设置温度下限
 * @param  value: 温度值 (0-50)
 */
void config_set_temp_low(uint8_t value)
{
    if (value >= TEMP_MIN && value <= TEMP_MAX)
    {
        /* 确保下限小于上限 */
        if (value < g_config.temp_high)
        {
            g_config.temp_low = value;
        }
    }
}

/**
 * @brief  设置湿度上限
 * @param  value: 湿度值 (0-100)
 */
void config_set_humi_high(uint8_t value)
{
    if (value >= HUMI_MIN && value <= HUMI_MAX)
    {
        /* 确保上限大于下限 */
        if (value > g_config.humi_low)
        {
            g_config.humi_high = value;
        }
    }
}

/**
 * @brief  设置湿度下限
 * @param  value: 湿度值 (0-100)
 */
void config_set_humi_low(uint8_t value)
{
    if (value >= HUMI_MIN && value <= HUMI_MAX)
    {
        /* 确保下限小于上限 */
        if (value < g_config.humi_high)
        {
            g_config.humi_low = value;
        }
    }
}

/**
 * @brief  设置定时时间
 * @param  minutes: 定时时间（分钟）
 */
void config_set_timer(uint16_t minutes)
{
    if (minutes >= TIMER_MIN && minutes <= TIMER_MAX)
    {
        g_config.timer_minutes = minutes;
    }
}

/**
 * @brief  设置定时开关
 * @param  enabled: 0=关闭, 1=开启
 */
void config_set_timer_enabled(uint8_t enabled)
{
    g_config.timer_enabled = enabled ? 1 : 0;
}

/**
 * @brief  设置工作模式
 * @param  mode: 工作模式
 */
void config_set_work_mode(work_mode_t mode)
{
    if (mode <= MODE_TIMER)
    {
        g_config.work_mode = mode;
    }
}

/**
 * @brief  增加当前调节项的值
 * @param  item: 调节项目
 */
void config_adjust_increase(adjust_item_t item)
{
    switch (item)
    {
        case ADJUST_TEMP_HIGH:
            if (g_config.temp_high < TEMP_MAX)
            {
                g_config.temp_high++;
                /* 确保上限大于下限 */
                if (g_config.temp_high <= g_config.temp_low)
                {
                    g_config.temp_high = g_config.temp_low + 1;
                }
            }
            break;
            
        case ADJUST_TEMP_LOW:
            if (g_config.temp_low < g_config.temp_high - 1)
            {
                g_config.temp_low++;
            }
            break;
            
        case ADJUST_HUMI_HIGH:
            if (g_config.humi_high < HUMI_MAX)
            {
                g_config.humi_high++;
            }
            break;
            
        case ADJUST_HUMI_LOW:
            if (g_config.humi_low < g_config.humi_high - 1)
            {
                g_config.humi_low++;
            }
            break;
            
        case ADJUST_TIMER:
            if (g_config.timer_minutes < TIMER_MAX)
            {
                /* 每次增加5分钟 */
                g_config.timer_minutes += 5;
                if (g_config.timer_minutes > TIMER_MAX)
                {
                    g_config.timer_minutes = TIMER_MAX;
                }
            }
            break;
            
        default:
            break;
    }
}

/**
 * @brief  减少当前调节项的值
 * @param  item: 调节项目
 */
void config_adjust_decrease(adjust_item_t item)
{
    switch (item)
    {
        case ADJUST_TEMP_HIGH:
            if (g_config.temp_high > g_config.temp_low + 1)
            {
                g_config.temp_high--;
            }
            break;
            
        case ADJUST_TEMP_LOW:
            if (g_config.temp_low > TEMP_MIN)
            {
                g_config.temp_low--;
            }
            break;
            
        case ADJUST_HUMI_HIGH:
            if (g_config.humi_high > g_config.humi_low + 1)
            {
                g_config.humi_high--;
            }
            break;
            
        case ADJUST_HUMI_LOW:
            if (g_config.humi_low > HUMI_MIN)
            {
                g_config.humi_low--;
            }
            break;
            
        case ADJUST_TIMER:
            if (g_config.timer_minutes > TIMER_MIN + 5)
            {
                /* 每次减少5分钟 */
                g_config.timer_minutes -= 5;
            }
            else
            {
                g_config.timer_minutes = TIMER_MIN;
            }
            break;
            
        default:
            break;
    }
}

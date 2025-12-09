/**
 * @file    app_config.h
 * @brief   系统配置管理头文件
 * @details 定义系统阈值参数结构体和配置管理接口
 */

#ifndef __APP_CONFIG_H__
#define __APP_CONFIG_H__

#if defined(__cplusplus)
extern "C" {
#endif

#include "stm32f10x.h"

/* 默认配置参数 */
#define DEFAULT_TEMP_HIGH       35      /* 默认温度上限 35°C */
#define DEFAULT_TEMP_LOW        10      /* 默认温度下限 10°C */
#define DEFAULT_HUMI_HIGH       80      /* 默认湿度上限 80% */
#define DEFAULT_HUMI_LOW        30      /* 默认湿度下限 30% */
#define DEFAULT_TIMER_MINUTES   60      /* 默认定时时间 60分钟 */

/* 参数范围限制 */
#define TEMP_MIN                0       /* 温度最小值 */
#define TEMP_MAX                50      /* 温度最大值 */
#define HUMI_MIN                0       /* 湿度最小值 */
#define HUMI_MAX                100     /* 湿度最大值 */
#define TIMER_MIN               1       /* 定时最小值（分钟） */
#define TIMER_MAX               1440    /* 定时最大值（24小时） */

/* 系统工作模式 */
typedef enum {
    MODE_AUTO = 0,      /* 自动模式：根据传感器自动控制 */
    MODE_MANUAL,        /* 手动模式：手动控制电机开关 */
    MODE_TIMER          /* 定时模式：定时触发浇水 */
} work_mode_t;

/* 系统配置结构体 */
typedef struct {
    uint8_t temp_high;          /* 温度上限阈值 (°C) */
    uint8_t temp_low;           /* 温度下限阈值 (°C) */
    uint8_t humi_high;          /* 湿度上限阈值 (%) */
    uint8_t humi_low;           /* 湿度下限阈值 (%) */
    uint16_t timer_minutes;     /* 定时时间 (分钟) */
    uint8_t timer_enabled;      /* 定时功能开关 0:关闭 1:开启 */
    work_mode_t work_mode;      /* 当前工作模式 */
} system_config_t;

/* 调节项目枚举（用于按键调节） */
typedef enum {
    ADJUST_NONE = 0,        /* 无调节（正常显示） */
    ADJUST_TEMP_HIGH,       /* 调节温度上限 */
    ADJUST_TEMP_LOW,        /* 调节温度下限 */
    ADJUST_HUMI_HIGH,       /* 调节湿度上限 */
    ADJUST_HUMI_LOW,        /* 调节湿度下限 */
    ADJUST_TIMER,           /* 调节定时时间 */
    ADJUST_MAX              /* 调节项目总数 */
} adjust_item_t;

/**
 * @brief  初始化系统配置
 * @note   加载默认配置参数
 */
void config_init(void);

/**
 * @brief  获取系统配置指针
 * @return 配置结构体指针
 */
system_config_t* config_get(void);

/**
 * @brief  设置温度上限
 * @param  value: 温度值 (0-50)
 */
void config_set_temp_high(uint8_t value);

/**
 * @brief  设置温度下限
 * @param  value: 温度值 (0-50)
 */
void config_set_temp_low(uint8_t value);

/**
 * @brief  设置湿度上限
 * @param  value: 湿度值 (0-100)
 */
void config_set_humi_high(uint8_t value);

/**
 * @brief  设置湿度下限
 * @param  value: 湿度值 (0-100)
 */
void config_set_humi_low(uint8_t value);

/**
 * @brief  设置定时时间
 * @param  minutes: 定时时间（分钟）
 */
void config_set_timer(uint16_t minutes);

/**
 * @brief  设置定时开关
 * @param  enabled: 0=关闭, 1=开启
 */
void config_set_timer_enabled(uint8_t enabled);

/**
 * @brief  设置工作模式
 * @param  mode: 工作模式
 */
void config_set_work_mode(work_mode_t mode);

/**
 * @brief  增加当前调节项的值
 * @param  item: 调节项目
 */
void config_adjust_increase(adjust_item_t item);

/**
 * @brief  减少当前调节项的值
 * @param  item: 调节项目
 */
void config_adjust_decrease(adjust_item_t item);

#if defined(__cplusplus)
}
#endif

#endif /* __APP_CONFIG_H__ */

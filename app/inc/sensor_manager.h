/**
 * @file    sensor_manager.h
 * @brief   传感器管理模块头文件
 * @details 实现非阻塞式DHT11温湿度传感器数据读取和管理
 */

#ifndef __SENSOR_MANAGER_H__
#define __SENSOR_MANAGER_H__

#if defined(__cplusplus)
extern "C" {
#endif

#include "stm32f10x.h"

/* DHT11采样周期（毫秒）*/
#define SENSOR_SAMPLE_PERIOD    2000    /* DHT11最小采样周期2秒 */

/* 传感器状态 */
typedef enum {
    SENSOR_OK = 0,          /* 传感器正常 */
    SENSOR_ERROR,           /* 传感器错误 */
    SENSOR_TIMEOUT,         /* 传感器超时 */
    SENSOR_BUSY             /* 传感器忙（采样中） */
} sensor_status_t;

/* 传感器数据结构体 */
typedef struct {
    uint8_t temperature;    /* 温度整数部分 (°C) */
    uint8_t humidity;       /* 湿度整数部分 (%) */
    uint8_t temp_decimal;   /* 温度小数部分 */
    uint8_t humi_decimal;   /* 湿度小数部分 */
    uint8_t valid;          /* 数据有效标志 0:无效 1:有效 */
    uint32_t timestamp;     /* 数据更新时间戳 */
} sensor_data_t;

/**
 * @brief  传感器管理模块初始化
 */
void sensor_init(void);

/**
 * @brief  传感器轮询处理（主循环调用）
 * @note   非阻塞式，在适当时机触发传感器读取
 */
void sensor_poll(void);

/**
 * @brief  获取传感器数据
 * @return 传感器数据结构体指针
 */
sensor_data_t* sensor_get_data(void);

/**
 * @brief  获取传感器状态
 * @return 传感器状态
 */
sensor_status_t sensor_get_status(void);

/**
 * @brief  强制触发一次传感器读取
 * @note   读取结果在下次poll时更新
 */
void sensor_trigger_read(void);

#if defined(__cplusplus)
}
#endif

#endif /* __SENSOR_MANAGER_H__ */

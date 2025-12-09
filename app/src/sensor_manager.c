/**
 * @file    sensor_manager.c
 * @brief   传感器管理模块实现
 * @details 实现非阻塞式DHT11温湿度传感器数据读取和管理
 */

#include "sensor_manager.h"
#include "DHT11.h"
#include "systick.h"

/* 传感器数据 */
static sensor_data_t g_sensor_data = {0};

/* 传感器状态 */
static sensor_status_t g_sensor_status = SENSOR_OK;

/* 上次采样时间 */
static uint32_t g_last_sample_tick = 0;

/* 是否需要立即采样标志 */
static uint8_t g_force_sample = 1;

/**
 * @brief  传感器管理模块初始化
 */
void sensor_init(void)
{
    /* DHT11初始化 */
    dht11_init();
    
    /* 初始化数据 */
    g_sensor_data.temperature = 0;
    g_sensor_data.humidity = 0;
    g_sensor_data.temp_decimal = 0;
    g_sensor_data.humi_decimal = 0;
    g_sensor_data.valid = 0;
    g_sensor_data.timestamp = 0;
    
    g_sensor_status = SENSOR_OK;
    g_last_sample_tick = 0;
    g_force_sample = 1;     /* 上电立即采样一次 */
}

/**
 * @brief  传感器轮询处理（主循环调用）
 * @note   非阻塞式，在适当时机触发传感器读取
 */
void sensor_poll(void)
{
    uint32_t current_tick = get_tick();
    dht11_data_t dht_data;
    dht11_status_t result;
    
    /* 检查是否需要采样 */
    if (g_force_sample || 
        (current_tick - g_last_sample_tick >= SENSOR_SAMPLE_PERIOD))
    {
        g_force_sample = 0;
        g_last_sample_tick = current_tick;
        
        /* 读取DHT11数据 */
        /* 注意：DHT11读取本身是阻塞的（约20ms），但在2秒周期内只执行一次 */
        result = dht11_read(&dht_data);
        
        if (result == DHT11_OK)
        {
            /* 更新传感器数据 */
            g_sensor_data.temperature = dht_data.temperature_int;
            g_sensor_data.humidity = dht_data.humidity_int;
            g_sensor_data.temp_decimal = dht_data.temperature_decimal;
            g_sensor_data.humi_decimal = dht_data.humidity_decimal;
            g_sensor_data.valid = 1;
            g_sensor_data.timestamp = current_tick;
            g_sensor_status = SENSOR_OK;
        }
        else if (result == DHT11_ERROR_TIMEOUT)
        {
            g_sensor_status = SENSOR_TIMEOUT;
            /* 保留上次有效数据，但标记为可能过期 */
        }
        else
        {
            g_sensor_status = SENSOR_ERROR;
        }
    }
}

/**
 * @brief  获取传感器数据
 * @return 传感器数据结构体指针
 */
sensor_data_t* sensor_get_data(void)
{
    return &g_sensor_data;
}

/**
 * @brief  获取传感器状态
 * @return 传感器状态
 */
sensor_status_t sensor_get_status(void)
{
    return g_sensor_status;
}

/**
 * @brief  强制触发一次传感器读取
 * @note   读取结果在下次poll时更新
 */
void sensor_trigger_read(void)
{
    g_force_sample = 1;
}

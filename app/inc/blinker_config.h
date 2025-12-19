/**
 * @file    blinker_config.h
 * @brief   Blinker平台配置文件
 * @details 包含WiFi配置、Blinker密钥和组件ID定义
 *
 * 使用步骤：
 * 1. 在Blinker App中创建设备，获取Secret Key
 * 2. 将Secret Key填入BLINKER_AUTH_KEY
 * 3. 配置家庭WiFi的SSID和密码
 * 4. 在App中创建组件，组件ID与下方定义保持一致
 */

#ifndef __BLINKER_CONFIG_H__
#define __BLINKER_CONFIG_H__

#if defined(__cplusplus)
extern "C" {
#endif

/*============================================================================*/
/*                              平台配置                                      */
/*============================================================================*/

/**
 * @brief  Blinker设备密钥
 * @note   在Blinker App中创建设备后获取
 *         格式：8位字母数字组合，如 "abc12345"
 */
#define BLINKER_AUTH_KEY "xxxxxxxx"

/**
 * @brief  WiFi配置
 * @note   填写能连接互联网的家庭WiFi
 */
#define WIFI_SSID "Mi14U"
#define WIFI_PASSWORD "88888888"

/*============================================================================*/
/*                              Blinker组件ID                                 */
/*============================================================================*/

/* 按钮组件 */
#define BLINKER_BTN_MOTOR "btn-motor" /* 电机开关按钮 */
#define BLINKER_BTN_MODE "btn-mode"   /* 模式切换按钮 */
#define BLINKER_BTN_TIMER "btn-timer" /* 定时开关按钮 */

/* 数值显示组件 */
#define BLINKER_NUM_TEMP "num-temp"   /* 当前温度 */
#define BLINKER_NUM_HUMI "num-humi"   /* 当前湿度 */
#define BLINKER_NUM_TIMER "num-timer" /* 定时剩余分钟 */

/* 滑块组件 */
#define BLINKER_SLI_TEMP_H "sli-temph" /* 温度上限滑块 */
#define BLINKER_SLI_TEMP_L "sli-templ" /* 温度下限滑块 */
#define BLINKER_SLI_HUMI_H "sli-humih" /* 湿度上限滑块 */
#define BLINKER_SLI_HUMI_L "sli-humil" /* 湿度下限滑块 */
#define BLINKER_SLI_TIMER "sli-timer"  /* 定时时间滑块 */

/* 文本组件 */
#define BLINKER_TXT_STATUS "txt-status" /* 设备状态文本 */
#define BLINKER_TXT_MODE "txt-mode"     /* 当前模式文本 */

/*============================================================================*/
/*                              通信配置                                      */
/*============================================================================*/

/* 数据上报周期（毫秒）*/
#define BLINKER_REPORT_INTERVAL 5000 /* 5秒上报一次状态 */

/* 心跳周期（毫秒）*/
#define BLINKER_HEARTBEAT_INTERVAL 30000 /* 30秒发送一次心跳 */

/* 命令缓冲区大小 */
#define BLINKER_CMD_BUF_SIZE 256

/* 串口数据分隔符 */
#define BLINKER_DATA_START '{' /* JSON数据起始 */
#define BLINKER_DATA_END '}'   /* JSON数据结束 */

#if defined(__cplusplus)
}
#endif

#endif /* __BLINKER_CONFIG_H__ */

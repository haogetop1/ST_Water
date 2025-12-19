/**
 * @file    main.c
 * @brief   自动浇水灌溉装置主程序
 * @details 基于STM32F103C8T6标准库的自动浇水灌溉系统
 *
 * 功能说明:
 * 1. 显示当前温湿度值和设定阈值
 * 2. 按键调整温湿度报警阈值上下限
 * 3. 温度高于上限或湿度低于下限时，触发水泵和蜂鸣器
 * 4. 湿度高于上限后自动关闭水泵和蜂鸣器
 * 5. 定时功能，到达设定时间触发浇水
 * 6. WiFi远程调整阈值和定时参数
 *
 * 硬件配置:
 * - DHT11: PB1
 * - OLED: PB6(SCL), PB7(SDA)
 * - 按键: PB5(K1), PB4(K2), PB3(K3), PA15(K4)
 * - 电机: PB8 (高电平有效)
 * - 蜂鸣器: PB9 (高电平有效)
 * - ESP01S: PA2(TX), PA3(RX)
 */

#include "main.h"
#include "alarm_ctrl.h"
#include "app_config.h"
#include "display.h"
#include "key_handler.h"
#include "motor.h"
#include "sensor_manager.h"
#include "watchdog.h"
#include "watering_timer.h"
#include "wifi_cmd.h"

/* Blinker远程控制模式 - 注释掉此宏则使用AP模式 */
#define USE_BLINKER_MODE 1

#if USE_BLINKER_MODE
#include "blinker.h"
#endif

/* 函数声明 */
void app_init(void);
void print_log(const char *sFormat, ...);
#if !USE_BLINKER_MODE
static void wifi_init_ap_mode(void);
#endif

/**
 * @brief  主函数
 */
int main(void) {
  /* 系统初始化 */
  app_init();

  print_log("=== Auto Watering System ===\n");

  /* 检查是否由看门狗复位 */
  if (watchdog_is_reset_source()) {
    print_log("WARNING: System reset by watchdog!\n");
  }

  print_log("System Init OK!\n");

  /* 主循环 - 无阻塞式轮询 */
  while (1) {
    /* 传感器数据采集（2秒周期） */
    sensor_poll();

    /* 按键处理 */
    key_handler_poll();

    /* 报警控制（温湿度检测） */
    alarm_poll();

    /* 定时浇水处理 */
    watering_timer_poll();

    /* WiFi/Blinker命令处理 */
#if USE_BLINKER_MODE
    blinker_poll();
#else
    wifi_cmd_poll();
#endif

    /* 显示刷新（200ms周期） */
    display_poll();

    /* 喂狗 - 防止看门狗复位 */
    watchdog_feed();
  }
}

/**
 * @brief  WiFi AP模式初始化
 * @note   配置ESP01S为AP模式，开启TCP服务器
 */
#if !USE_BLINKER_MODE
static void wifi_init_ap_mode(void) {
  uint8_t retry = 3;

  print_log("WiFi AP Mode Init...\n");

  while (retry--) {
    if (wifi_cmd_start_server()) {
      print_log("WiFi AP Mode OK!\n");
      print_log("SSID: %s\n", ESP_AP_SSID);
      print_log("PASS: %s\n", ESP_AP_PASSWORD);
      print_log("IP: 192.168.4.1\n");
      print_log("Server Port: %d\n", ESP_AP_PORT);
      return;
    }
    delay_ms(1000);
  }

  print_log("WiFi AP Mode Init Failed!\n");
}
#endif

/**
 * @brief  应用初始化
 * @note   初始化所有模块
 */
void app_init(void) {
  /* BSP层初始化 */
  systick_init();          /* 系统滴答定时器 */
  SystemCoreClockUpdate(); /* 更新系统时钟 */
  SEGGER_RTT_Init();       /* RTT调试 */
  dwt_init();              /* DWT延时 */

  /* 外设初始化 */
  OLED_Init();          /* OLED显示屏 */
  uart1_init(115200);   /* 调试串口 */
  beep_init();          /* 蜂鸣器 */
  LED13_Init();         /* LED指示灯 */
  button_init();        /* 按键GPIO */
  Button_EXTI_Config(); /* 按键外部中断 */

  /* 应用层模块初始化 */
  config_init();         /* 系统配置 */
  sensor_init();         /* 传感器管理 */
  alarm_init();          /* 报警控制（包含电机初始化） */
  watering_timer_init(); /* 定时浇水 */
  key_handler_init();    /* 按键处理 */
  display_init();        /* 显示模块 */

  /* WiFi模块初始化 */
#if USE_BLINKER_MODE
  wifi_cmd_init(); /* WiFi命令处理（ESP01S UART初始化）*/
  blinker_init();  /* Blinker云平台连接 */
#else
  wifi_cmd_init();     /* WiFi命令处理 */
  wifi_init_ap_mode(); /* 配置AP模式 */
#endif

  /* 看门狗初始化（放在最后，确保所有模块初始化完成）*/
  watchdog_init();
}

/**
 * @brief  日志打印函数
 * @param  sFormat: 格式化字符串
 * @note   使用SEGGER RTT输出
 */
void print_log(const char *sFormat, ...) {
  va_list ParamList;
  va_start(ParamList, sFormat);
  SEGGER_RTT_vprintf(0, sFormat, &ParamList);
  va_end(ParamList);
}

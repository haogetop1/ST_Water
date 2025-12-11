/**
 * @file    wifi_cmd.c
 * @brief   WiFi命令解析模块实现
 * @details 实现手机端WiFi远程控制命令的解析和响应
 *
 * 命令格式: CMD:PARAM1,PARAM2\r\n
 *
 * 支持的命令:
 * - SET_TEMP:HIGH,LOW     设置温度阈值上下限
 * - SET_HUMI:HIGH,LOW     设置湿度阈值上下限
 * - SET_TIMER:MINUTES     设置定时时间（分钟）
 * - TIMER:ON              开启定时功能
 * - TIMER:OFF             关闭定时功能
 * - MOTOR:ON              手动开启电机（任何模式）
 * - MOTOR:OFF             手动关闭电机（任何模式）
 * - MODE:AUTO/MANU/TIME   切换工作模式
 * - GET_STATUS            获取当前状态
 */

#include "wifi_cmd.h"
#include "alarm_ctrl.h"
#include "app_config.h"
#include "esp01s.h"
#include "key_handler.h"
#include "sensor_manager.h"
#include "watering_timer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*============================================================================*/
/*                              私有变量                                      */
/*============================================================================*/

/* 客户端数据 */
static esp_client_data_t g_client_data;

/* 响应缓冲区 */
static char g_response_buf[128];

/*============================================================================*/
/*                              私有函数                                      */
/*============================================================================*/

/**
 * @brief  发送响应到客户端
 */
static void send_response(uint8_t client_id, const char *response) {
  esp_send_to_client(client_id, response);
}

/**
 * @brief  解析SET_TEMP命令
 */
static void cmd_set_temp(const char *params) {
  char *comma;
  int high, low;

  comma = strchr(params, ',');
  if (comma != NULL) {
    high = atoi(params);
    low = atoi(comma + 1);

    if (high > low && high <= TEMP_MAX && low >= TEMP_MIN) {
      config_set_temp_high((uint8_t)high);
      config_set_temp_low((uint8_t)low);
    }
  }
}

/**
 * @brief  解析SET_HUMI命令
 */
static void cmd_set_humi(const char *params) {
  char *comma;
  int high, low;

  comma = strchr(params, ',');
  if (comma != NULL) {
    high = atoi(params);
    low = atoi(comma + 1);

    if (high > low && high <= HUMI_MAX && low >= HUMI_MIN) {
      config_set_humi_high((uint8_t)high);
      config_set_humi_low((uint8_t)low);
    }
  }
}

/**
 * @brief  温度阈值加减命令
 * @param  target: 'H'=上限, 'L'=下限
 * @param  dir: '+'=增加, '-'=减少
 */
static void cmd_temp_adjust(char target, char dir) {
  if (target == 'H') {
    if (dir == '+')
      config_adjust_increase(ADJUST_TEMP_HIGH);
    else
      config_adjust_decrease(ADJUST_TEMP_HIGH);
  } else if (target == 'L') {
    if (dir == '+')
      config_adjust_increase(ADJUST_TEMP_LOW);
    else
      config_adjust_decrease(ADJUST_TEMP_LOW);
  }
}

/**
 * @brief  湿度阈值加减命令
 * @param  target: 'H'=上限, 'L'=下限
 * @param  dir: '+'=增加, '-'=减少
 */
static void cmd_humi_adjust(char target, char dir) {
  if (target == 'H') {
    if (dir == '+')
      config_adjust_increase(ADJUST_HUMI_HIGH);
    else
      config_adjust_decrease(ADJUST_HUMI_HIGH);
  } else if (target == 'L') {
    if (dir == '+')
      config_adjust_increase(ADJUST_HUMI_LOW);
    else
      config_adjust_decrease(ADJUST_HUMI_LOW);
  }
}

/**
 * @brief  定时时间加减命令
 * @param  dir: '+'=增加, '-'=减少
 */
static void cmd_timer_adjust(char dir) {
  if (dir == '+')
    config_adjust_increase(ADJUST_TIMER);
  else
    config_adjust_decrease(ADJUST_TIMER);

  /* 如果定时已启用，重置定时器 */
  if (config_get()->timer_enabled) {
    watering_timer_reset();
  }
}

/**
 * @brief  解析SET_TIMER命令
 */
static void cmd_set_timer(const char *params) {
  int minutes = atoi(params);

  if (minutes >= TIMER_MIN && minutes <= TIMER_MAX) {
    config_set_timer((uint16_t)minutes);

    /* 如果定时已启用，重置定时器 */
    if (config_get()->timer_enabled) {
      watering_timer_reset();
    }
  }
}

/**
 * @brief  解析TIMER命令
 */
static void cmd_timer(const char *params) {
  if (strncmp(params, "ON", 2) == 0) {
    config_set_timer_enabled(1);
    watering_timer_reset();
  } else if (strncmp(params, "OFF", 3) == 0) {
    config_set_timer_enabled(0);
    watering_timer_stop();
  }
}

/**
 * @brief  解析MOTOR命令
 * @note   WiFi手动控制电机，任何模式下均可使用
 */
static void cmd_motor(const char *params) {
  /* WiFi手动控制电机，不受工作模式限制 */
  if (strncmp(params, "ON", 2) == 0) {
    alarm_manual_start();
  } else if (strncmp(params, "OFF", 3) == 0) {
    alarm_manual_stop();
  }
}

/**
 * @brief  解析MODE命令
 */
static void cmd_mode(const char *params) {
  if (strncmp(params, "AUTO", 4) == 0) {
    config_set_work_mode(MODE_AUTO);
    config_set_timer_enabled(0);
    watering_timer_stop();
  } else if (strncmp(params, "MANU", 4) == 0) {
    config_set_work_mode(MODE_MANUAL);
  } else if (strncmp(params, "TIME", 4) == 0) {
    config_set_work_mode(MODE_TIMER);
    config_set_timer_enabled(1);
    watering_timer_reset();
  }
}

/**
 * @brief  处理GET_STATUS命令
 */
static void cmd_get_status(uint8_t client_id) {
  system_config_t *config = config_get();
  sensor_data_t *sensor = sensor_get_data();
  alarm_info_t *alarm = alarm_get_info();
  timer_info_t *timer = watering_timer_get_info();
  const char *mode_str;

  switch (config->work_mode) {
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

  sprintf(g_response_buf,
          "T:%d,H:%d,TH:%d,TL:%d,HH:%d,HL:%d,M:%s,R:%d,TR:%d\r\n",
          sensor->temperature, sensor->humidity, config->temp_high,
          config->temp_low, config->humi_high, config->humi_low, mode_str,
          alarm->motor_running, timer->remain_minutes);

  send_response(client_id, g_response_buf);
}

/**
 * @brief  解析并执行命令
 */
static void parse_command(uint8_t client_id, const char *cmd_data) {
  char *colon;

  /* 查找命令分隔符 */
  colon = strchr(cmd_data, ':');

  if (colon == NULL) {
    /* 无参数命令 */
    if (strncmp(cmd_data, "GET_STATUS", 10) == 0) {
      cmd_get_status(client_id);
      return;
    }
    /* 温度阈值加减命令: TEMP_H+, TEMP_H-, TEMP_L+, TEMP_L- */
    else if (strncmp(cmd_data, "TEMP_H+", 7) == 0) {
      cmd_temp_adjust('H', '+');
      send_response(client_id, "OK\r\n");
      return;
    } else if (strncmp(cmd_data, "TEMP_H-", 7) == 0) {
      cmd_temp_adjust('H', '-');
      send_response(client_id, "OK\r\n");
      return;
    } else if (strncmp(cmd_data, "TEMP_L+", 7) == 0) {
      cmd_temp_adjust('L', '+');
      send_response(client_id, "OK\r\n");
      return;
    } else if (strncmp(cmd_data, "TEMP_L-", 7) == 0) {
      cmd_temp_adjust('L', '-');
      send_response(client_id, "OK\r\n");
      return;
    }
    /* 湿度阈值加减命令: HUMI_H+, HUMI_H-, HUMI_L+, HUMI_L- */
    else if (strncmp(cmd_data, "HUMI_H+", 7) == 0) {
      cmd_humi_adjust('H', '+');
      send_response(client_id, "OK\r\n");
      return;
    } else if (strncmp(cmd_data, "HUMI_H-", 7) == 0) {
      cmd_humi_adjust('H', '-');
      send_response(client_id, "OK\r\n");
      return;
    } else if (strncmp(cmd_data, "HUMI_L+", 7) == 0) {
      cmd_humi_adjust('L', '+');
      send_response(client_id, "OK\r\n");
      return;
    } else if (strncmp(cmd_data, "HUMI_L-", 7) == 0) {
      cmd_humi_adjust('L', '-');
      send_response(client_id, "OK\r\n");
      return;
    }
    /* 定时时间加减命令: TIMER+, TIMER- */
    else if (strncmp(cmd_data, "TIMER+", 6) == 0) {
      cmd_timer_adjust('+');
      send_response(client_id, "OK\r\n");
      return;
    } else if (strncmp(cmd_data, "TIMER-", 6) == 0) {
      cmd_timer_adjust('-');
      send_response(client_id, "OK\r\n");
      return;
    }
    /* 模拟按键命令: KEY_SEL, KEY_ADD, KEY_SUB */
    else if (strncmp(cmd_data, "KEY_SEL", 7) == 0) {
      /* 模拟KEY1(PB5)：选择调节项目 */
      key_handler_wifi_select();
      send_response(client_id, "OK\r\n");
      return;
    } else if (strncmp(cmd_data, "KEY_ADD", 7) == 0) {
      /* 模拟KEY2(PB4)：增加当前调节项 */
      key_handler_wifi_add();
      send_response(client_id, "OK\r\n");
      return;
    } else if (strncmp(cmd_data, "KEY_SUB", 7) == 0) {
      /* 模拟KEY3(PB3)：减少当前调节项 */
      key_handler_wifi_sub();
      send_response(client_id, "OK\r\n");
      return;
    } else if (strncmp(cmd_data, "KEY_MODE", 8) == 0) {
      /* 模拟KEY4(PA15)：切换模式/确认退出 */
      key_handler_wifi_mode();
      send_response(client_id, "OK\r\n");
      return;
    }
  } else {
    /* 有参数命令 */
    if (strncmp(cmd_data, "SET_TEMP:", 9) == 0) {
      cmd_set_temp(colon + 1);
      send_response(client_id, "OK\r\n");
    } else if (strncmp(cmd_data, "SET_HUMI:", 9) == 0) {
      cmd_set_humi(colon + 1);
      send_response(client_id, "OK\r\n");
    } else if (strncmp(cmd_data, "SET_TIMER:", 10) == 0) {
      cmd_set_timer(colon + 1);
      send_response(client_id, "OK\r\n");
    } else if (strncmp(cmd_data, "TIMER:", 6) == 0) {
      cmd_timer(colon + 1);
      send_response(client_id, "OK\r\n");
    } else if (strncmp(cmd_data, "MOTOR:", 6) == 0) {
      cmd_motor(colon + 1);
      send_response(client_id, "OK\r\n");
    } else if (strncmp(cmd_data, "MODE:", 5) == 0) {
      cmd_mode(colon + 1);
      send_response(client_id, "OK\r\n");
    } else {
      send_response(client_id, "ERR:UNKNOWN\r\n");
    }
  }
}

/*============================================================================*/
/*                              公共函数                                      */
/*============================================================================*/

/**
 * @brief  WiFi命令模块初始化
 */
void wifi_cmd_init(void) {
  /* ESP-01S模块初始化 */
  esp_init();

  memset(&g_client_data, 0, sizeof(g_client_data));
}

/**
 * @brief  启动WiFi AP服务器
 * @return 1=成功, 0=失败
 */
uint8_t wifi_cmd_start_server(void) {
  if (esp_start_ap_server() == ESP_OK) {
    return 1;
  }
  return 0;
}

/**
 * @brief  WiFi命令轮询处理（主循环调用）
 */
void wifi_cmd_poll(void) {
  /* ESP模块轮询 */
  esp_poll();

  /* 检查是否有客户端数据 */
  if (esp_get_client_data(&g_client_data)) {
    /* 解析并执行命令 */
    parse_command(g_client_data.client_id, (char *)g_client_data.data);
  }
}

/**
 * @brief  发送状态数据到客户端
 */
void wifi_cmd_send_status(uint8_t client_id) { cmd_get_status(client_id); }

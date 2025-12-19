/**
 * @file    blinker.c
 * @brief   Blinker物联网平台通信模块实现
 * @details 实现与Blinker云平台的通信，支持远程控制
 *
 * 通信协议：
 * - ESP01S 烧录 Blinker Arduino 固件后作为透传桥接
 * - STM32 发送JSON格式数据到ESP01S
 * - ESP01S 自动处理MQTT连接和云端通信
 *
 * 数据格式：
 * - 下发命令: {"btn-motor":"on"} 或 {"sli-temph":80}
 * - 上报数据: {"num-temp":25,"num-humi":60}
 */

#include "blinker.h"
#include "alarm_ctrl.h"
#include "app_config.h"
#include "esp01s.h"
#include "sensor_manager.h"
#include "systick.h"
#include "watering_timer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*============================================================================*/
/*                              外部函数声明                                  */
/*============================================================================*/

extern void print_log(const char *sFormat, ...);

/*============================================================================*/
/*                              私有变量                                      */
/*============================================================================*/

/* Blinker连接状态 */
static blinker_state_t g_blinker_state = BLINKER_STATE_IDLE;

/* 命令接收缓冲区 */
static char g_cmd_buffer[BLINKER_CMD_BUF_SIZE];
static uint16_t g_cmd_index = 0;
static uint8_t g_cmd_receiving = 0; /* 是否正在接收JSON数据 */

/* 上报定时器 */
static uint32_t g_last_report_tick = 0;

/* 发送缓冲区 */
static char g_send_buffer[256];

/*============================================================================*/
/*                              私有函数                                      */
/*============================================================================*/

/**
 * @brief  发送数据到ESP01S（透传给Blinker）
 */
static void blinker_send_raw(const char *data) {
  /* ESP01S作为透传桥接，直接发送JSON数据 */
  esp_send_cmd(data, "OK", 500);
}

/**
 * @brief  解析JSON中的键值对
 * @param  json: JSON字符串
 * @param  key: 要查找的键
 * @param  value: 输出值缓冲区
 * @param  value_size: 缓冲区大小
 * @return 1=找到, 0=未找到
 */
static uint8_t parse_json_value(const char *json, const char *key, char *value,
                                uint16_t value_size) {
  char search_key[64];
  char *key_pos;
  char *value_start;
  char *value_end;
  uint16_t len;

  /* 构造搜索模式: "key": 或 "key":*/
  sprintf(search_key, "\"%s\":", key);
  key_pos = strstr(json, search_key);
  if (key_pos == NULL) {
    return 0;
  }

  /* 移动到值起始位置 */
  value_start = key_pos + strlen(search_key);

  /* 跳过空格 */
  while (*value_start == ' ') {
    value_start++;
  }

  /* 判断值类型：字符串或数字 */
  if (*value_start == '"') {
    /* 字符串值 */
    value_start++; /* 跳过引号 */
    value_end = strchr(value_start, '"');
    if (value_end == NULL) {
      return 0;
    }
  } else {
    /* 数字或布尔值 */
    value_end = value_start;
    while (*value_end != ',' && *value_end != '}' && *value_end != '\0') {
      value_end++;
    }
  }

  /* 复制值 */
  len = (uint16_t)(value_end - value_start);
  if (len >= value_size) {
    len = value_size - 1;
  }
  memcpy(value, value_start, len);
  value[len] = '\0';

  return 1;
}

/**
 * @brief  处理按钮命令
 */
static void handle_button_command(const char *key, const char *value) {
  print_log("Blinker BTN: %s = %s\n", key, value);

  /* 电机开关按钮 */
  if (strcmp(key, BLINKER_BTN_MOTOR) == 0) {
    if (strcmp(value, "on") == 0) {
      alarm_manual_start();
    } else {
      alarm_manual_stop();
    }
  }
  /* 模式切换按钮 */
  else if (strcmp(key, BLINKER_BTN_MODE) == 0) {
    work_mode_t mode = config_get()->work_mode;
    if (mode == MODE_AUTO) {
      config_set_work_mode(MODE_MANUAL);
    } else if (mode == MODE_MANUAL) {
      config_set_work_mode(MODE_TIMER);
      config_set_timer_enabled(1);
      watering_timer_reset();
    } else {
      config_set_work_mode(MODE_AUTO);
      config_set_timer_enabled(0);
      watering_timer_stop();
    }
  }
  /* 定时开关按钮 */
  else if (strcmp(key, BLINKER_BTN_TIMER) == 0) {
    if (strcmp(value, "on") == 0) {
      config_set_timer_enabled(1);
      watering_timer_reset();
    } else {
      config_set_timer_enabled(0);
      watering_timer_stop();
    }
  }
}

/**
 * @brief  处理滑块命令
 */
static void handle_slider_command(const char *key, int value) {
  print_log("Blinker SLI: %s = %d\n", key, value);

  /* 温度上限 */
  if (strcmp(key, BLINKER_SLI_TEMP_H) == 0) {
    if (value > config_get()->temp_low && value <= TEMP_MAX) {
      config_set_temp_high((uint8_t)value);
    }
  }
  /* 温度下限 */
  else if (strcmp(key, BLINKER_SLI_TEMP_L) == 0) {
    if (value < config_get()->temp_high && value >= TEMP_MIN) {
      config_set_temp_low((uint8_t)value);
    }
  }
  /* 湿度上限 */
  else if (strcmp(key, BLINKER_SLI_HUMI_H) == 0) {
    if (value > config_get()->humi_low && value <= HUMI_MAX) {
      config_set_humi_high((uint8_t)value);
    }
  }
  /* 湿度下限 */
  else if (strcmp(key, BLINKER_SLI_HUMI_L) == 0) {
    if (value < config_get()->humi_high && value >= HUMI_MIN) {
      config_set_humi_low((uint8_t)value);
    }
  }
  /* 定时时间 */
  else if (strcmp(key, BLINKER_SLI_TIMER) == 0) {
    if (value >= TIMER_MIN && value <= TIMER_MAX) {
      config_set_timer((uint16_t)value);
      if (config_get()->timer_enabled) {
        watering_timer_reset();
      }
    }
  }
}

/**
 * @brief  解析Blinker命令
 */
static void parse_blinker_command(const char *json) {
  char value_buf[64];

  /* 检查各种按钮 */
  if (parse_json_value(json, BLINKER_BTN_MOTOR, value_buf, sizeof(value_buf))) {
    handle_button_command(BLINKER_BTN_MOTOR, value_buf);
    return;
  }
  if (parse_json_value(json, BLINKER_BTN_MODE, value_buf, sizeof(value_buf))) {
    handle_button_command(BLINKER_BTN_MODE, value_buf);
    return;
  }
  if (parse_json_value(json, BLINKER_BTN_TIMER, value_buf, sizeof(value_buf))) {
    handle_button_command(BLINKER_BTN_TIMER, value_buf);
    return;
  }

  /* 检查各种滑块 */
  if (parse_json_value(json, BLINKER_SLI_TEMP_H, value_buf,
                       sizeof(value_buf))) {
    handle_slider_command(BLINKER_SLI_TEMP_H, atoi(value_buf));
    return;
  }
  if (parse_json_value(json, BLINKER_SLI_TEMP_L, value_buf,
                       sizeof(value_buf))) {
    handle_slider_command(BLINKER_SLI_TEMP_L, atoi(value_buf));
    return;
  }
  if (parse_json_value(json, BLINKER_SLI_HUMI_H, value_buf,
                       sizeof(value_buf))) {
    handle_slider_command(BLINKER_SLI_HUMI_H, atoi(value_buf));
    return;
  }
  if (parse_json_value(json, BLINKER_SLI_HUMI_L, value_buf,
                       sizeof(value_buf))) {
    handle_slider_command(BLINKER_SLI_HUMI_L, atoi(value_buf));
    return;
  }
  if (parse_json_value(json, BLINKER_SLI_TIMER, value_buf, sizeof(value_buf))) {
    handle_slider_command(BLINKER_SLI_TIMER, atoi(value_buf));
    return;
  }

  /* 心跳查询 */
  if (strstr(json, "get") != NULL || strstr(json, "query") != NULL) {
    blinker_report_status();
  }
}

/**
 * @brief  处理ESP01S接收到的数据
 */
static void process_esp_data(const char *data, uint16_t len) {
  uint16_t i;

  for (i = 0; i < len; i++) {
    char ch = data[i];

    /* 检测JSON开始 */
    if (ch == BLINKER_DATA_START) {
      g_cmd_receiving = 1;
      g_cmd_index = 0;
    }

    /* 接收JSON数据 */
    if (g_cmd_receiving) {
      if (g_cmd_index < BLINKER_CMD_BUF_SIZE - 1) {
        g_cmd_buffer[g_cmd_index++] = ch;
      }

      /* 检测JSON结束 */
      if (ch == BLINKER_DATA_END) {
        g_cmd_buffer[g_cmd_index] = '\0';
        g_cmd_receiving = 0;

        /* 解析命令 */
        print_log("Blinker RX: %s\n", g_cmd_buffer);
        parse_blinker_command(g_cmd_buffer);

        g_cmd_index = 0;
      }
    }
  }
}

/*============================================================================*/
/*                              公共函数                                      */
/*============================================================================*/

/**
 * @brief  Blinker模块初始化
 */
void blinker_init(void) {
  char cmd_buf[128];

  print_log("Blinker Init...\n");

  g_blinker_state = BLINKER_STATE_IDLE;
  g_cmd_index = 0;
  g_cmd_receiving = 0;
  g_last_report_tick = get_tick();

  /* ESP01S已在esp_init()中初始化 */

  /* 测试AT */
  if (esp_send_cmd("AT", "OK", ESP_TIMEOUT_SHORT) != ESP_OK) {
    print_log("ESP01S not responding!\n");
    g_blinker_state = BLINKER_STATE_ERROR;
    return;
  }

  /* 设置STA模式 */
  g_blinker_state = BLINKER_STATE_WIFI_CONNECTING;
  print_log("Connecting WiFi: %s\n", WIFI_SSID);

  if (esp_send_cmd("AT+CWMODE=1", "OK", ESP_TIMEOUT_SHORT) != ESP_OK) {
    print_log("Set STA mode failed!\n");
    g_blinker_state = BLINKER_STATE_ERROR;
    return;
  }

  /* 连接WiFi */
  sprintf(cmd_buf, "AT+CWJAP=\"%s\",\"%s\"", WIFI_SSID, WIFI_PASSWORD);
  if (esp_send_cmd(cmd_buf, "OK", ESP_TIMEOUT_LONG) != ESP_OK) {
    /* 有时连接需要更长时间，再等待一下 */
    if (esp_wait_response("WIFI GOT IP", 5000) != ESP_OK) {
      print_log("WiFi connect failed!\n");
      g_blinker_state = BLINKER_STATE_ERROR;
      return;
    }
  }

  g_blinker_state = BLINKER_STATE_WIFI_CONNECTED;
  print_log("WiFi Connected!\n");

  /* 查询IP地址 */
  esp_clear_buffer();
  esp_send_cmd("AT+CIFSR", "OK", ESP_TIMEOUT_SHORT);
  print_log("IP: %s\n", esp_get_buffer());

  /*
   * 注意：实际连接Blinker云平台需要ESP01S烧录Blinker固件
   * Blinker固件会自动处理MQTT连接，STM32只需透传数据
   * 这里假设ESP01S已烧录Blinker固件并自动连接云端
   */
  g_blinker_state = BLINKER_STATE_CLOUD_CONNECTING;

  /* 发送Blinker初始化命令（如果使用Blinker AT固件）*/
  /* 格式取决于具体固件版本 */

  g_blinker_state = BLINKER_STATE_CLOUD_CONNECTED;
  print_log("Blinker Ready!\n");
}

/**
 * @brief  Blinker轮询处理
 */
void blinker_poll(void) {
  esp_client_data_t esp_data;
  uint32_t current_tick;

  if (g_blinker_state == BLINKER_STATE_ERROR) {
    return;
  }

  /* ESP模块轮询 */
  esp_poll();

  /* 检查是否有数据接收 */
  if (esp_get_client_data(&esp_data)) {
    process_esp_data((char *)esp_data.data, esp_data.data_len);
  }

  /* 定时上报状态 */
  current_tick = get_tick();
  if (current_tick - g_last_report_tick >= BLINKER_REPORT_INTERVAL) {
    g_last_report_tick = current_tick;

    if (g_blinker_state == BLINKER_STATE_CLOUD_CONNECTED) {
      blinker_report_status();
    }
  }
}

/**
 * @brief  获取Blinker连接状态
 */
blinker_state_t blinker_get_state(void) { return g_blinker_state; }

/**
 * @brief  检查是否已连接云平台
 */
uint8_t blinker_is_connected(void) {
  return (g_blinker_state == BLINKER_STATE_CLOUD_CONNECTED) ? 1 : 0;
}

/**
 * @brief  发送字符串数据到云端
 */
void blinker_send_data(const char *key, const char *value) {
  sprintf(g_send_buffer, "{\"%s\":\"%s\"}", key, value);
  blinker_send_raw(g_send_buffer);
}

/**
 * @brief  发送数值到云端
 */
void blinker_send_number(const char *key, int value) {
  sprintf(g_send_buffer, "{\"%s\":%d}", key, value);
  blinker_send_raw(g_send_buffer);
}

/**
 * @brief  发送状态到云端（带文本和状态）
 */
void blinker_send_state(const char *key, const char *text, const char *state) {
  sprintf(g_send_buffer, "{\"%s\":{\"text\":\"%s\",\"state\":\"%s\"}}", key,
          text, state);
  blinker_send_raw(g_send_buffer);
}

/**
 * @brief  上报所有设备状态
 */
void blinker_report_status(void) {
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

  /* 构造完整的状态JSON */
  sprintf(g_send_buffer,
          "{\"%s\":%d,\"%s\":%d,\"%s\":%d,"
          "\"%s\":\"%s\",\"%s\":\"%s\"}",
          BLINKER_NUM_TEMP, sensor->temperature, BLINKER_NUM_HUMI,
          sensor->humidity, BLINKER_NUM_TIMER, timer->remain_minutes,
          BLINKER_TXT_MODE, mode_str, BLINKER_BTN_MOTOR,
          alarm->motor_running ? "on" : "off");

  print_log("Blinker TX: %s\n", g_send_buffer);
  blinker_send_raw(g_send_buffer);
}

#ifndef __SYSTICK_H
#define __SYSTICK_H

#include "main.h"


extern uint32_t g_systick_ms;

// 函数声明
void systick_init(void);      // 初始化滴答定时器
uint32_t get_tick(void);      // 获取当前系统运行毫秒数
void delay_us(uint32_t us);  // 微秒级延时函数
void delay_ms(uint32_t ms);  // 毫秒级延时函数

#endif

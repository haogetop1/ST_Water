#ifndef __SYSTICK_H
#define __SYSTICK_H

#include "main.h"

#define DWT_BASE (0xE0001000UL)
#define DWT    ((DWT_Type *) DWT_BASE)  // 定义 DWT 结构体

typedef struct {
    __IO uint32_t CTRL;      // DWT 控制寄存器
    __IO uint32_t CYCCNT;    // 周期计数寄存器
    __IO uint32_t CPICNT;    // CPI 计数器
    __IO uint32_t EXCCNT;    // 异常计数器
    __IO uint32_t SNAPCNT;   // 快照计数器
} DWT_Type;



// 函数声明
void systick_init(void);      // 初始化滴答定时器
uint32_t get_tick(void);      // 获取当前系统运行毫秒数

void delay_us(uint32_t us);  // 微秒级延时函数
void delay_ms(uint32_t ms);  // 毫秒级延时函数
void dwt_init(void);        // 初始化DWT计数器
#endif

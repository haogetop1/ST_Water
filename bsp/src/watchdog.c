/**
 * @file    watchdog.c
 * @brief   看门狗模块实现
 * @details 使用IWDG独立看门狗，程序异常时自动复位
 *
 * IWDG特点:
 * - 独立于主时钟，使用LSI（约40kHz）
 * - 一旦启动无法关闭（除非复位）
 * - 适用于检测程序跑飞或死循环
 *
 * 配置说明:
 * - 预分频: 256
 * - 重装载值: 312
 * - 超时时间: 256 * 312 / 40000 ≈ 2秒
 */

#include "watchdog.h"
#include "stm32f10x_iwdg.h"
#include "stm32f10x_rcc.h"

/*============================================================================*/
/*                              私有变量                                      */
/*============================================================================*/

/* 看门狗复位标志 */
static uint8_t g_iwdg_reset_flag = 0;

/*============================================================================*/
/*                              公共函数                                      */
/*============================================================================*/

/**
 * @brief  看门狗初始化
 */
void watchdog_init(void) {
  /* 检查是否由IWDG复位引起 */
  if (RCC_GetFlagStatus(RCC_FLAG_IWDGRST) != RESET) {
    g_iwdg_reset_flag = 1;
    /* 清除复位标志 */
    RCC_ClearFlag();
  } else {
    g_iwdg_reset_flag = 0;
  }

  /* 使能对IWDG_PR和IWDG_RLR寄存器的写操作 */
  IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);

  /*
   * 设置预分频值
   * LSI ≈ 40kHz
   * 预分频256: 40kHz / 256 = 156.25Hz
   */
  IWDG_SetPrescaler(IWDG_Prescaler_256);

  /*
   * 设置重装载值
   * 超时时间 = 重装载值 / 156.25Hz
   * 312 / 156.25 ≈ 2秒
   */
  IWDG_SetReload(312);

  /* 重装载IWDG计数器 */
  IWDG_ReloadCounter();

  /* 使能IWDG */
  IWDG_Enable();
}

/**
 * @brief  喂狗
 */
void watchdog_feed(void) {
  /* 重装载IWDG计数器，防止复位 */
  IWDG_ReloadCounter();
}

/**
 * @brief  检查是否由看门狗复位引起的启动
 */
uint8_t watchdog_is_reset_source(void) { return g_iwdg_reset_flag; }

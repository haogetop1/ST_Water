/**
 ******************************************************************************
 * @file    Project/STM32F10x_StdPeriph_Template/stm32f10x_it.c
 * @author  MCD Application Team
 * @version V3.6.0
 * @date    20-September-2021
 * @brief   Main Interrupt Service Routines.
 *          This file provides template for all exceptions handler and
 *          peripherals interrupt service routine.
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2011 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */

/* Includes ------------------------------------------------------------------*/
#include "stm32f10x_it.h"
#include "SEGGER_RTT.h"
#include "core_cm3.h"

/** @addtogroup STM32F10x_StdPeriph_Template
 * @{
 */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/******************************************************************************/
/*            Cortex-M3 Processor Exceptions Handlers                         */
/******************************************************************************/

/**
 * @brief  This function handles NMI exception.
 * @param  None
 * @retval None
 */
void NMI_Handler(void) {}

/**
 * @brief  This function handles Hard Fault exception.
 * @param  None
 * @retval None
 */
void HardFault_Handler(void) {
  /* 获取堆栈指针（根据发生异常时使用的堆栈）*/
  __asm volatile("TST LR, #4      \n" /* 检查LR bit[2]确定使用MSP还是PSP */
                 "ITE EQ          \n"
                 "MRSEQ R0, MSP   \n" /* 如果是MSP */
                 "MRSNE R0, PSP   \n" /* 如果是PSP */
                 "B HardFault_Handler_C \n");
}

/**
 * @brief  HardFault处理函数（C语言部分）
 * @param  stack_frame: 堆栈帧指针
 * @note   打印异常信息后触发系统复位
 */
void HardFault_Handler_C(uint32_t *stack_frame) {
  volatile uint32_t r0 = stack_frame[0];
  volatile uint32_t r1 = stack_frame[1];
  volatile uint32_t r2 = stack_frame[2];
  volatile uint32_t r3 = stack_frame[3];
  volatile uint32_t r12 = stack_frame[4];
  volatile uint32_t lr = stack_frame[5];  /* 返回地址 */
  volatile uint32_t pc = stack_frame[6];  /* 异常发生地址 */
  volatile uint32_t psr = stack_frame[7]; /* 程序状态寄存器 */

  /* 获取故障状态寄存器 */
  volatile uint32_t cfsr = SCB->CFSR;   /* 可配置故障状态寄存器 */
  volatile uint32_t hfsr = SCB->HFSR;   /* 硬故障状态寄存器 */
  volatile uint32_t dfsr = SCB->DFSR;   /* 调试故障状态寄存器 */
  volatile uint32_t afsr = SCB->AFSR;   /* 辅助故障状态寄存器 */
  volatile uint32_t mmfar = SCB->MMFAR; /* 内存管理故障地址 */
  volatile uint32_t bfar = SCB->BFAR;   /* 总线故障地址 */

  /* 通过RTT打印异常信息 */
  SEGGER_RTT_printf(0, "\r\n\r\n");
  SEGGER_RTT_printf(0, "========== HARD FAULT ==========\r\n");
  SEGGER_RTT_printf(0, "R0  = 0x%08X\r\n", r0);
  SEGGER_RTT_printf(0, "R1  = 0x%08X\r\n", r1);
  SEGGER_RTT_printf(0, "R2  = 0x%08X\r\n", r2);
  SEGGER_RTT_printf(0, "R3  = 0x%08X\r\n", r3);
  SEGGER_RTT_printf(0, "R12 = 0x%08X\r\n", r12);
  SEGGER_RTT_printf(0, "LR  = 0x%08X\r\n", lr);
  SEGGER_RTT_printf(0, "PC  = 0x%08X  <- Fault Address\r\n", pc);
  SEGGER_RTT_printf(0, "PSR = 0x%08X\r\n", psr);
  SEGGER_RTT_printf(0, "--------------------------------\r\n");
  SEGGER_RTT_printf(0, "CFSR  = 0x%08X\r\n", cfsr);
  SEGGER_RTT_printf(0, "HFSR  = 0x%08X\r\n", hfsr);
  SEGGER_RTT_printf(0, "DFSR  = 0x%08X\r\n", dfsr);
  SEGGER_RTT_printf(0, "AFSR  = 0x%08X\r\n", afsr);
  SEGGER_RTT_printf(0, "MMFAR = 0x%08X\r\n", mmfar);
  SEGGER_RTT_printf(0, "BFAR  = 0x%08X\r\n", bfar);
  SEGGER_RTT_printf(0, "=================================\r\n");
  SEGGER_RTT_printf(0, "System will reset...\r\n\r\n");

  /* 避免编译器警告（unused variable） */
  (void)r0;
  (void)r1;
  (void)r2;
  (void)r3;
  (void)r12;
  (void)lr;
  (void)pc;
  (void)psr;
  (void)cfsr;
  (void)hfsr;
  (void)dfsr;
  (void)afsr;
  (void)mmfar;
  (void)bfar;

  /* 短暂延时确保RTT输出完成 */
  for (volatile uint32_t i = 0; i < 1000000; i++)
    ;

  /* 触发系统复位 */
  NVIC_SystemReset();
}

/**
 * @brief  This function handles Memory Manage exception.
 * @param  None
 * @retval None
 */
void MemManage_Handler(void) {
  /* Go to infinite loop when Memory Manage exception occurs */
  while (1) {
  }
}

/**
 * @brief  This function handles Bus Fault exception.
 * @param  None
 * @retval None
 */
void BusFault_Handler(void) {
  /* Go to infinite loop when Bus Fault exception occurs */
  while (1) {
  }
}

/**
 * @brief  This function handles Usage Fault exception.
 * @param  None
 * @retval None
 */
void UsageFault_Handler(void) {
  /* Go to infinite loop when Usage Fault exception occurs */
  while (1) {
  }
}

/**
 * @brief  This function handles SVCall exception.
 * @param  None
 * @retval None
 */
void SVC_Handler(void) {}

/**
 * @brief  This function handles Debug Monitor exception.
 * @param  None
 * @retval None
 */
void DebugMon_Handler(void) {}

/**
 * @brief  This function handles PendSVC exception.
 * @param  None
 * @retval None
 */
void PendSV_Handler(void) {}

/**
 * @brief  This function handles SysTick Handler.
 * @param  None
 * @retval None
 */
// void SysTick_Handler(void)
// {

// }

/******************************************************************************/
/*                 STM32F10x Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handler for the used peripheral(s) (PPP), for the  */
/*  available peripheral interrupt handler's name please refer to the startup */
/*  file (startup_stm32f10x_xx.s).                                            */
/******************************************************************************/

/**
 * @brief  This function handles PPP interrupt request.
 * @param  None
 * @retval None
 */
/*void PPP_IRQHandler(void)
{
}*/

/**
 * @}
 */

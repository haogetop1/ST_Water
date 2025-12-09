/**
 * @file    motor.h
 * @brief   水泵电机驱动头文件
 * @details 使用PB8引脚通过MOS管控制直流水泵电机，高电平有效
 */

#ifndef __MOTOR_H__
#define __MOTOR_H__

#if defined(__cplusplus)
extern "C" {
#endif

#include "stm32f10x.h"

/* 电机引脚定义 */
#define MOTOR_PIN       GPIO_Pin_8      /* 电机控制引脚 */
#define MOTOR_PORT      GPIOB           /* 电机端口 */
#define MOTOR_RCC       RCC_APB2Periph_GPIOB  /* 电机端口时钟 */

/* 电机状态枚举 */
typedef enum {
    MOTOR_STATE_OFF = 0,    /* 电机关闭 */
    MOTOR_STATE_ON = 1      /* 电机开启 */
} motor_state_t;

/**
 * @brief  电机初始化
 * @note   配置PB8为推挽输出，默认关闭电机
 */
void motor_init(void);

/**
 * @brief  设置电机状态
 * @param  state: 电机状态 MOTOR_STATE_ON或MOTOR_STATE_OFF
 */
void motor_set(motor_state_t state);

/**
 * @brief  获取电机当前状态
 * @return 电机状态 MOTOR_STATE_ON或MOTOR_STATE_OFF
 */
motor_state_t motor_get_state(void);

/**
 * @brief  切换电机状态
 */
void motor_toggle(void);

#if defined(__cplusplus)
}
#endif

#endif /* __MOTOR_H__ */

/**
 * @file    motor.c
 * @brief   水泵电机驱动实现
 * @details 使用PB8引脚通过MOS管控制直流水泵电机，高电平有效
 */

#include "motor.h"

/* 电机当前状态 */
static motor_state_t g_motor_state = MOTOR_STATE_OFF;

/**
 * @brief  电机初始化
 * @note   配置PB8为推挽输出，默认关闭电机
 */
void motor_init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    /* 使能GPIOB时钟 */
    RCC_APB2PeriphClockCmd(MOTOR_RCC, ENABLE);
    
    /* 配置PB8为推挽输出 */
    GPIO_InitStructure.GPIO_Pin = MOTOR_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(MOTOR_PORT, &GPIO_InitStructure);
    
    /* 默认关闭电机 */
    GPIO_ResetBits(MOTOR_PORT, MOTOR_PIN);
    g_motor_state = MOTOR_STATE_OFF;
}

/**
 * @brief  设置电机状态
 * @param  state: 电机状态 MOTOR_STATE_ON或MOTOR_STATE_OFF
 */
void motor_set(motor_state_t state)
{
    if (state == MOTOR_STATE_ON)
    {
        GPIO_SetBits(MOTOR_PORT, MOTOR_PIN);    /* 高电平开启电机 */
        g_motor_state = MOTOR_STATE_ON;
    }
    else
    {
        GPIO_ResetBits(MOTOR_PORT, MOTOR_PIN);  /* 低电平关闭电机 */
        g_motor_state = MOTOR_STATE_OFF;
    }
}

/**
 * @brief  获取电机当前状态
 * @return 电机状态 MOTOR_STATE_ON或MOTOR_STATE_OFF
 */
motor_state_t motor_get_state(void)
{
    return g_motor_state;
}

/**
 * @brief  切换电机状态
 */
void motor_toggle(void)
{
    if (g_motor_state == MOTOR_STATE_ON)
    {
        motor_set(MOTOR_STATE_OFF);
    }
    else
    {
        motor_set(MOTOR_STATE_ON);
    }
}

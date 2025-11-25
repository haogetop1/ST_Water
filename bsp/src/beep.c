#include "beep.h"

enum {BEEP_OFF = 0, BEEP_ON = !BEEP_OFF};
void beep_init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE); //使能GPIOB时钟

    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = BEEP_PIN;               //PB8
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;        //推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;       //速度50
    GPIO_Init(BEEP_PORT, &GPIO_InitStructure);                 //初始化GPIOB9

    GPIO_ResetBits(BEEP_PORT, BEEP_PIN); //蜂鸣器关闭

}

void beep_set(beep_state state)
{
    if (state == beep_state_on) 
    {
        GPIO_SetBits(BEEP_PORT, BEEP_PIN); //蜂鸣器打开
    } 
    else 
    {
        GPIO_ResetBits(BEEP_PORT, BEEP_PIN); //蜂鸣器关闭
    }
}

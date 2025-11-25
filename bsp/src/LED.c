#include "LED.h"

void LED13_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = LED13_PIN;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(LED13_PORT, &GPIO_InitStructure);
	
	GPIO_SetBits(LED13_PORT,LED13_PIN );
}

void LED13_set(led_state state)
{
	if (state == LED_ON) 
	{
		GPIO_ResetBits(LED13_PORT, LED13_PIN); //LED打开
	} 
	else 
	{
		GPIO_SetBits(LED13_PORT, LED13_PIN); //LED关闭
	}
}

void LED13_toggle(void)
{
	if (GPIO_ReadOutputDataBit(LED13_PORT, LED13_PIN) == Bit_SET) 
	{
		GPIO_ResetBits(LED13_PORT, LED13_PIN); // LED打开
	} 
	else 
	{
		GPIO_SetBits(LED13_PORT, LED13_PIN); // LED关闭
	}
}





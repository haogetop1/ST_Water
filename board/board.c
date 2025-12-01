#include "board.h"

// #define USE_OLD_DLAY 1

static uint32_t systick_us = 0;
//static uint32_t systick_ms = 0;

void board_init(void)
{
	SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK_Div8);	//选择外部时钟
	systick_us=SystemCoreClock/8000000;	      				//为系统时钟的1/8
//	systick_ms=(uint32_t)systick_us*1000;					//每毫秒SysTick的VAL减的数目  	
}

void delay_us(uint32_t us)
{
	#if defined(USE_OLD_DELAY)
	uint32_t systickCount;	
	uint32_t count = us * systick_us;
	
	if(us == 1)
	{
		SysTick->LOAD=count - 8;
	}
	else
	{
		SysTick->LOAD=count -10; 	//时间加载
	}	
	
	SysTick->VAL=0x00;        	//清空计数器	
	SysTick->CTRL|=SysTick_CTRL_ENABLE_Msk ; //开始计数	  
	
	do
	{
		systickCount=SysTick->CTRL;
	}while((systickCount&0x01)&&!(systickCount&(1<<16))); //等待时间到达   
	SysTick->CTRL&=~SysTick_CTRL_ENABLE_Msk; //关闭计数器
	SysTick->VAL =0X00;       //清空计数器		
	
	#else

    SysTick->LOAD = (SystemCoreClock / 1000000) * us - 1; 
    SysTick->VAL = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

    // 等待 COUNTFLAG=1
    while((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0);

    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk; // 关闭


	#endif
}

void delay_ms(uint32_t ms){ delay_us(ms * 1000); }

void delay_1us(uint32_t us){ delay_us(us); }

void delay_1ms(uint32_t ms){ delay_us(ms * 1000); }


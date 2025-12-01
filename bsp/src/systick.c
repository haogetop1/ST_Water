#include "systick.h"

uint32_t g_systick_ms;

void delay_us(uint32_t us)
{

    SysTick->LOAD = (SystemCoreClock / 1000000) * us - 1; 
    SysTick->VAL = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

    // 等待 COUNTFLAG=1
    while((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0);

    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk; // 关闭

}

void delay_ms(uint32_t ms)
{
    while(ms--)
    {
        delay_us(1000);
    }
}

void systick_init(void)
{
    // 配置系统滴答定时器，1ms中断一次
    if(SysTick_Config(SystemCoreClock / 1000))
    {
        // 配置失败，进入死循环
        while(1);
    }
}

void SysTick_Handler(void)
{


    static uint32_t counter = 0;
    g_systick_ms++;
    
    counter++;
    if (counter >= 1000) // 理论上应该是 1秒
    {
        counter = 0;
        // 翻转 PC13 (这里用寄存器操作为了不依赖其他库，简单粗暴)
        GPIOC->ODR ^= GPIO_Pin_13; 
    }
}

 uint32_t get_tick(void)
 {
 	// print_log("systick:%d\n",g_systick_ms);
     // 返回系统运行的毫秒数
     return g_systick_ms;
 }

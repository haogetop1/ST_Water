#include "systick.h"
#include "core_cm3.h"

uint32_t g_systick_ms = 0;    // 每1ms增加1
uint8_t g_systick_10_ms = 0;  // 每10ms增加1
uint8_t g_systick_100_ms = 0; // 每100ms增加1
uint8_t g_systick_1s = 0;    // 每1s增加1


void dwt_init(void)
{
    // 使能DWT
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    // 复位计数器
    DWT->CYCCNT = 0;
    // 使能CYCCNT计数器
    DWT->CTRL |= 0x01;
}

void delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t cycles = (SystemCoreClock / 1000000) * us;
    
    // 处理计数器溢出
    if (cycles > (0xFFFFFFFF - start)) 
    {
        // 需要处理溢出情况
        while (DWT->CYCCNT > start) {
            // 等待计数器回绕
        }
        start = 0;
    }
    
    while ((DWT->CYCCNT - start) < cycles) {
        // 忙等待
    }
}

void delay_ms(uint32_t ms)
{
    while (ms--)
    {
        delay_us(1000);
    }
}

void systick_init(void)
{
    // 配置系统滴答定时器，每1ms中断一次
    if(SysTick_Config(SystemCoreClock / 1000))
    {
        // 配置失败，进入死循环
        while(1);
    }
}




void SysTick_Handler(void)
{

    g_systick_ms++;
    // static uint32_t counter = 0;
    
    // counter++;
    // if (counter >= 1000) // 理论上应该是 1秒
    // {
    //     counter = 0;
    //     // 翻转 PC13 (这里用寄存器操作为了不依赖其他库，简单粗暴)
    //     GPIOC->ODR ^= GPIO_Pin_13; 
    // }
}

 uint32_t get_tick(void)
 {
 	// print_log("systick:%d\n",g_systick_ms);
     // 返回系统运行的毫秒数
     return g_systick_ms;
 }

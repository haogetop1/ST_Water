#include "button.h"
#include "timer.h"
#include "stm32f10x.h"


void button_init(void)
{
    
    // 1. 开 AFIO 时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);

    // 2. 禁用 JTAG，保留 SWD
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);

    // 3. 开 GPIO 时钟（此时 GPIO 才能正确控制 PB3/PA15）
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    // 4. 配置 PA15
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    // GPIO_InitStructure.GPIO_Mode=GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 5. 配置 PB3 PB4 PB5
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    // GPIO_InitStructure.GPIO_Mode=GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    
    GPIO_Init(GPIOB, &GPIO_InitStructure);
}



void Button_EXTI_Config(void)
{
    EXTI_InitTypeDef EXTI_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);

    // 所有按键配置为下降沿中断

    // PB3 → EXTI3
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource3);

    // PB4 → EXTI4
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource4);

    // PB5 → EXTI5
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource5);

    // PA15 → EXTI15
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource15);

    // 通用 EXTI 配置
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;

    // EXTI3
    EXTI_InitStructure.EXTI_Line = EXTI_Line3;
    EXTI_Init(&EXTI_InitStructure);

    // EXTI4
    EXTI_InitStructure.EXTI_Line = EXTI_Line4;
    EXTI_Init(&EXTI_InitStructure);

    // EXTI5
    EXTI_InitStructure.EXTI_Line = EXTI_Line5;
    EXTI_Init(&EXTI_InitStructure);

    // EXTI15
    EXTI_InitStructure.EXTI_Line = EXTI_Line15;
    EXTI_Init(&EXTI_InitStructure);

    // NVIC
    NVIC_InitTypeDef NVIC_InitStructure;

    // 合并中断：EXTI3、EXTI4、EXTI9_5、EXTI15_10
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;

    NVIC_InitStructure.NVIC_IRQChannel = EXTI3_IRQn;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = EXTI4_IRQn;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = EXTI9_5_IRQn;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
    NVIC_Init(&NVIC_InitStructure);
}


void EXTI3_IRQHandler(void)
{
    Button_EXTI_IRQHandler();
}

void EXTI4_IRQHandler(void)
{
    Button_EXTI_IRQHandler();
}

void EXTI9_5_IRQHandler(void)
{
    Button_EXTI_IRQHandler();
}

void EXTI15_10_IRQHandler(void)
{
    Button_EXTI_IRQHandler();
}


static volatile Key_Type key_flag = KEY_NONE;

void Button_EXTI_IRQHandler(void)
{
    // PB3
    if (EXTI_GetITStatus(EXTI_Line3) != RESET)
    {
        print_log("PB3 EXTI_Line3 IRQ Triggered\r\n");
        key_flag = KEY_PB3;
        EXTI_ClearITPendingBit(EXTI_Line3);
    }

    // PB4
    if (EXTI_GetITStatus(EXTI_Line4) != RESET)
    {
        print_log("PB4 EXTI_Line4 IRQ Triggered\r\n");
        key_flag = KEY_PB4;
        EXTI_ClearITPendingBit(EXTI_Line4);
    }

    // PB5
    if (EXTI_GetITStatus(EXTI_Line5) != RESET)
    {
        print_log("PB5 EXTI_Line5 IRQ Triggered\r\n");
        key_flag = KEY_PB5;
        EXTI_ClearITPendingBit(EXTI_Line5);
    }

    // PA15
    if (EXTI_GetITStatus(EXTI_Line15) != RESET)
    {
        print_log("PA15 EXTI_Line15 IRQ Triggered\r\n");
        key_flag = KEY_PA15;
        EXTI_ClearITPendingBit(EXTI_Line15);
    }
}

Key_Type Button_Scan(void)
{
	static uint32_t last_tick = 0;

	if (key_flag != KEY_NONE)
	{
		// 消抖（要求你有 SysTick 或定时器 1ms 计数器）
		if (get_tick() - last_tick > 20)     // 20ms消抖
		{
            print_log("ready to report key %d\r\n", key_flag);
			last_tick = get_tick();
			Key_Type ret = key_flag;
			key_flag = KEY_NONE;
			return ret;
		}
	}

	return KEY_NONE;
}




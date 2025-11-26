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


#if defined(NO_USE_EXTI)

// 定义按键状态机状态
#define KEY_STATE_IDLE      0  // 空闲
#define KEY_STATE_DEBOUNCE  1  // 消抖中 (初次检测到按下)
#define KEY_STATE_PRESSED   2  // 已按下，等待释放


// 按键管理结构体
typedef struct
{
    GPIO_TypeDef *port;     // GPIO 端口 (如 GPIOA, GPIOB)
    uint16_t pin;           // GPIO 引脚 (如 GPIO_Pin_3, GPIO_Pin_15)
    uint8_t current_state;  // 按键当前状态机状态 (IDLE, DEBOUNCE, PRESSED)
    uint32_t last_time;     // 上次扫描时间戳
} key_t;

// **4个按键的配置数组**
static key_t g_keys[KEY_NUM] = 
{
    // 请确保 PA15/PB3/PB4/PB5 相关的时钟都已开启！
    // 假设 PB3、PB4、PB5、PA15 时钟在 Key_Init 中开启
    [KEY_B3]  = {GPIOB, GPIO_Pin_3, KEY_STATE_IDLE, 0},
    [KEY_B4]  = {GPIOB, GPIO_Pin_4, KEY_STATE_IDLE, 0},
    [KEY_B5]  = {GPIOB, GPIO_Pin_5, KEY_STATE_IDLE, 0},
    [KEY_A15] = {GPIOA, GPIO_Pin_15, KEY_STATE_IDLE, 0},
};








/**
  * @brief  读取当前按键的实际电平状态
  * @param  p_key: 指向按键结构体的指针
  * @retval 0: 按下 (低电平)；1: 释放 (高电平)
  */
static uint8_t key_getpinstate(key_t *p_key)
{
    // 由于你配置了上拉输入，所以低电平（0）表示按下
    // ReadInputDataBit 返回 0 (低) 或 1 (高)
    return GPIO_ReadInputDataBit(p_key->port, p_key->pin);
}

/**
 * @brief  根据按键索引获取按键结构体指针
 * @param  index: 按键索引 (keyindex_e)
 * @retval 指向对应按键结构体的指针；如果索引越界，返回 NULL
 */

key_t* get_keystruct_by_index(keyindex_e index)
{
    if (index >= KEY_NUM)
    {
        return NULL; // 索引越界，返回 NULL
    }
    return &g_keys[index];
}


/**
 * @brief  多按键扫描函数，需在主循环中频繁调用
 * @param  key_index: (出参) 如果检测到按键，通过此指针返回按键索引 (KEY_B3, KEY_A15等)
 * @return 按键事件 (KEY_EVENT_NONE 或 KEY_EVENT_SHORT_PRESS)
 */
keyevent_e key_scan(keyindex_e *key_index)
{
    uint32_t current_tick = get_tick();
    
    // 遍历所有按键
    for (keyindex_e i = 0; i < KEY_NUM; i++)
    {
        key_t *p_key = &g_keys[i];

        // --- 核心逻辑：时间片轮询 (非阻塞) ---
        // 只有距离上次扫描超过 20ms，才执行按键检测
        if (current_tick - p_key->last_time < 20)
        {
            continue; // 不到时间，跳过当前按键的扫描
        }
        
        // **更新时间戳**
        p_key->last_time = current_tick;

        // --- 核心逻辑：状态机 ---
        switch (p_key->current_state)
        {
            case KEY_STATE_IDLE: // 状态0：空闲
                // 检测到低电平（按下）
                if (key_getpinstate(p_key) == 0)
                {
                    p_key->current_state = KEY_STATE_DEBOUNCE; 
                }
                break;

            case KEY_STATE_DEBOUNCE: // 状态1：消抖确认
                // 再次检测，如果仍是低电平，说明是真按下
                if (key_getpinstate(p_key) == 0)
                {
                    p_key->current_state = KEY_STATE_PRESSED; // 转移到等待释放
                    *key_index = i;                          // 返回按键索引
                    return KEY_EVENT_SHORT_PRESS;            // 返回短按事件！
                }
                else
                {
                    p_key->current_state = KEY_STATE_IDLE; // 是抖动，回到空闲
                }
                break;

            case KEY_STATE_PRESSED: // 状态2：等待释放
                // 检测到高电平（松手）
                if (key_getpinstate(p_key) == 1)
                {
                    p_key->current_state = KEY_STATE_IDLE; // 回到空闲
                }
                break;
        }
    }

    return KEY_EVENT_NONE; // 本次循环没有按键事件发生
}


#else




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

#endif


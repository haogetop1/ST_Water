#include "DHT11.h"
#include "board.h"

// 设置DHT11引脚为输出模式
static void dht11_pin_output(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    GPIO_InitStructure.GPIO_Pin = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;  // 推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

// 设置DHT11引脚为输入模式
static void dht11_pin_input(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    GPIO_InitStructure.GPIO_Pin = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  // 上拉输入
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

// 输出高电平
static void dht11_set_high(void)
{
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
}

// 输出低电平
static void dht11_set_low(void)
{
    GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
}

// 等待引脚变为指定电平,带超时检测
// level: 0-等待低电平, 1-等待高电平
// 返回: 0-成功, 1-超时
static uint8_t dht11_wait_level(uint8_t level, uint16_t timeout_us)
{
    uint16_t count = 0;
    
    while(DHT11_READ() != level)
    {
        delay_us(1);
        count++;
        if(count >= timeout_us)
        {
            return 1;  // 超时
        }
    }
    return 0;  // 成功
}

// DHT11初始化
void dht11_init(void)
{
    // 使能GPIO时钟
    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);
    
    // 默认设置为输出模式,输出高电平
    dht11_pin_output();
    dht11_set_high();
}

// 读取DHT11数据
dht11_status_t dht11_read(dht11_data_t *data)
{
    uint8_t i, j;
    uint8_t buffer[5] = {0};  // 5字节数据缓冲区
    uint8_t bit_value;
    
    // 1. 主机发送起始信号
    dht11_pin_output();
    dht11_set_low();
    delay_ms(18);  // 拉低至少18ms
    dht11_set_high();
    delay_us(30);  // 拉高20-40us
    
    // 2. 切换到输入模式,等待DHT11响应
    dht11_pin_input();
    
    // 等待DHT11拉低(响应信号)
    if(dht11_wait_level(0, DHT11_TIMEOUT_US))
    {
        return DHT11_ERROR_TIMEOUT;
    }
    
    // 等待DHT11拉高
    if(dht11_wait_level(1, DHT11_TIMEOUT_US))
    {
        return DHT11_ERROR_TIMEOUT;
    }
    
    // 等待DHT11再次拉低(准备发送数据)
    if(dht11_wait_level(0, DHT11_TIMEOUT_US))
    {
        return DHT11_ERROR_TIMEOUT;
    }
    
    // 3. 接收40位数据(5字节)
    for(i = 0; i < 5; i++)
    {
        for(j = 0; j < 8; j++)
        {
            // 等待数据位开始(从低电平变高电平)
            if(dht11_wait_level(1, DHT11_TIMEOUT_US))
            {
                return DHT11_ERROR_TIMEOUT;
            }
            
            // 延时30us后判断高电平持续时间
            // 如果此时还是高电平,则为数据'1'(高电平约70us)
            // 如果已经变为低电平,则为数据'0'(高电平约26-28us)
            delay_us(30);
            
            if(DHT11_READ())
            {
                bit_value = 1;  // 数据位为1
                // 等待这一位结束(变为低电平)
                if(dht11_wait_level(0, DHT11_TIMEOUT_US))
                {
                    return DHT11_ERROR_TIMEOUT;
                }
            }
            else
            {
                bit_value = 0;  // 数据位为0
            }
            
            // 将位数据存入缓冲区(高位在前)
            buffer[i] <<= 1;
            buffer[i] |= bit_value;
        }
    }
    
    // 4. 校验数据
    if(buffer[4] != (buffer[0] + buffer[1] + buffer[2] + buffer[3]))
    {
        return DHT11_ERROR_CHECKSUM;
    }
    
    // 5. 存储数据
    data->humidity_int = buffer[0];
    data->humidity_decimal = buffer[1];
    data->temperature_int = buffer[2];
    data->temperature_decimal = buffer[3];
    data->checksum = buffer[4];
    
    return DHT11_OK;
}

#include "main.h"	





void app_init(void);
void print_log(const char * sFormat,...);

int main(void)
{
	app_init();
	//uint8_t humi_int, humi_dec, temp_int, temp_dec;
	dht11_data_t dht11_data;
    dht11_status_t status;
	
	


	print_log("System Init OK!\n");

	

	// beep_set(beep_state_on);
	while(1)
	{
		// //测试延迟时间是否准确
		// // 清除 PB1 的 MODE[1:0] + CNF[1:0]
		// GPIOB->CRL &= ~(0x0F << (1 * 4));

		// // MODE = 01 (输出 10MHz)，CNF = 00 (通用推挽输出)
		// GPIOB->CRL |=  ((0x1 << (1 * 4)));   // MODE = 01
		// // CNF 默认 00，无需 OR

		// GPIOB->BRR = GPIO_BRR_BR1;  // PB1 拉低
		// // delay_ms(20);
		// // delay_us(200);

		// GPIOB->BSRR = GPIO_BSRR_BS1; // PB1 拉高
		// // delay_ms(20);
		// // delay_us(200);


		#if defined(NO_USE_EXTI)
		keyindex_e key_idx = KEY_NUM;
		keyevent_e key_event = KEY_EVENT_NONE;

			// 1. 扫描按键
			key_event = key_scan(&key_idx);
			
			// 3. 处理按键事件
			if (key_event == KEY_EVENT_SHORT_PRESS)
			{
				switch (key_idx)
				{
					case KEY_B3:
						// 按键 PB3 的逻辑：翻转 LED
						print_log("Key B3 Pressed\n");
						OLED_ShowNum(3,1,3,1);
						break;
						
					case KEY_B4:
						// 按键 PB4 的逻辑：做点别的...
						print_log("Key B4 Pressed\n");
						OLED_ShowNum(2,1,2,1);
						break;

					case KEY_B5:
						// ...
						print_log("Key B5 Pressed\n");
						OLED_ShowNum(1,1,1,1);
						break;

					case KEY_A15:
						// ...
						print_log("Key A15 Pressed\n");
						OLED_ShowNum(4,1,4,1);
						break;
						
					default:
						break;
				}
			}
			
			delay_us(1);

		#else
		Key_Type key = Button_Scan();

		switch (key)
		{
			case KEY_PB3:
				print_log("KEY_PB3 Pressed\n");
				OLED_ShowString(3,1,"PB3");
				break;

			case KEY_PB4:
				print_log("KEY_PB4 Pressed\n");
				OLED_ShowString(2,1,"PB4");
				break;

			case KEY_PB5:
				print_log("KEY_PB5 Pressed\n");
				OLED_ShowString(1,1,"PB5");
				break;

			case KEY_PA15:
				print_log("KEY_PA15 Pressed\n");
				OLED_ShowString(4,1,"PA15");
				break;

			default:
				break;



		}
		#endif
			
		// #if 0
		status = dht11_read(&dht11_data);
        
        if(status == DHT11_OK)
        {
            print_log("Humid: %d.%d %%\r\n", 
                   dht11_data.humidity_int, 
                   dht11_data.humidity_decimal);
            print_log("Temperature: %d.%d C\r\n", 
                   dht11_data.temperature_int, 
                   dht11_data.temperature_decimal);
        }
        else if(status == DHT11_ERROR_TIMEOUT)
        {
            print_log("DHT11 read timeout!\r\n");
        }
        else if(status == DHT11_ERROR_CHECKSUM)
        {
            print_log("DHT11 charity error!\r\n");
        }
        
        delay_ms(2000);  // DHT11采样周期不能小于2秒
	}
		
}


void app_init(void)
{
	SEGGER_RTT_Init();
	OLED_Init();
	uart1_init(115200);
	SystemCoreClockUpdate();
	systick_init();
	beep_init();
	LED13_Init();
	button_init();
	Button_EXTI_Config();
	dht11_init();
}

void print_log(const char * sFormat,...)
{
	va_list ParamList;
	va_start(ParamList,sFormat);
	SEGGER_RTT_vprintf(0,sFormat,&ParamList);
	va_end(ParamList);
}


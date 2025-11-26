#include "main.h"	






void print_log(const char * sFormat,...);

int main(void)
{
	

	
	

	SEGGER_RTT_Init();
	OLED_Init();
	
	OLED_ShowString(1,1,"hi");

	SystemCoreClockUpdate();
	systick_init();
	beep_init();
	LED13_Init();
	button_init();
	Button_EXTI_Config();
	print_log("System Init OK!\n");


	// beep_set(beep_state_on);
	while(1)
	{
		
		
		

		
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
			
		
	}

}


void print_log(const char * sFormat,...)
{
	va_list ParamList;
	va_start(ParamList,sFormat);
	SEGGER_RTT_vprintf(0,sFormat,&ParamList);
	va_end(ParamList);
}

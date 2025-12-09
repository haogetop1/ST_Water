#ifndef __MAIN_H
#define __MAIN_H


	#if defined(__cplusplus)
	extern "C" {
	#endif
#include "stm32f10x.h"
#include "stm32f10x_conf.h"
#include "stm32f10x_it.h"
#include "core_cm3.h"
#include "stm32f10x.h"
#include "SEGGER_RTT.h"
#include "SEGGER_RTT_Conf.h"
#include "stdarg.h"
#include "OLED.h"
#include "string.h"
#include "systick.h"
#include "esp01s.h"		
#include "display.h"


#include "uart.h"
#include "stdio.h"
#include "beep.h"
#include "button.h"
#include "LED.h"
#include "DHT11.h"


// #include "motor.h"
		


void print_log(const char * sFormat,...);
		
		
#if defined(__cplusplus)
}

#endif

#endif
	
	

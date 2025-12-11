#ifndef __BUTTON_H__
#define __BUTTON_H__

#if defined(__cplusplus)
extern "C" {
#endif
#include "main.h"





	




typedef enum
{
    KEY_NONE = 0,
    KEY_PB5,
    KEY_PB4,
    KEY_PB3,
    KEY_PA15
} Key_Type;


void Button_EXTI_IRQHandler(void);
Key_Type Button_Scan(void);
void Button_EXTI_Config(void);

void button_init(void);


#if defined(__cplusplus)
}

#endif

#endif


#ifndef __LED_H
#define __LED_H


#include "main.h"

#define LED13_PIN        GPIO_Pin_13
#define LED13_PORT      GPIOC

typedef enum {
    LED_OFF = 0,
    LED_ON = !LED_OFF
} led_state;

void LED13_Init(void);
void LED13_set(led_state state);
void LED13_toggle(void);
#endif

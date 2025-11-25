#ifndef __BEEP_H__
#define __BEEP_H__

#if defined(__cplusplus)
extern "C" {
#endif
#include "main.h"


#define BEEP_PIN GPIO_Pin_9
#define BEEP_PORT GPIOB

typedef enum {
    beep_state_on = 0,
    beep_state_off = 1
} beep_state;

void beep_init(void);
void beep_set(beep_state state);
#if defined(__cplusplus)
}

#endif

#endif

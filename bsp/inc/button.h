#ifndef __BUTTON_H__
#define __BUTTON_H__

#if defined(__cplusplus)
extern "C" {
#endif
#include "main.h"





// 定义按键索引 (方便 main.c 使用)
typedef enum
{
    KEY_B5 = 0, // PB5
    KEY_B4,     // PB4
    KEY_B3,     // PB3
    KEY_A15,    // PA15
    KEY_NUM     // 按键总数，为 4
} keyindex_e;

// 按键事件类型 (用于返回给 main.c)
typedef enum
{
    KEY_EVENT_NONE = 0,
    KEY_EVENT_SHORT_PRESS, // 短按事件 (按下并消抖成功)
    KEY_EVENT_LONG_PRESS,  // 长按事件 (可选)
} keyevent_e;

// // 前置声明不完整类型
// typedef struct key_t key_t;



void button_init(void);
keyevent_e key_scan(keyindex_e *key_index);



#if defined(__cplusplus)
}

#endif

#endif

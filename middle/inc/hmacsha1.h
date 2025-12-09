#ifndef __HMACSHA1_H__
#define __HMACSHA1_H__

#include <stdint.h>
#include <string.h>

// 上下文结构体
typedef struct {
    uint32_t state[5];
    uint32_t count[2];
    unsigned char buffer[64];
} sha1_context_t;

// 函数声明
void hmac_sha1(unsigned char *key, int key_len, unsigned char *text, int text_len, unsigned char *hmac);

#endif

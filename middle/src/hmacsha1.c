#include "hmacsha1.h"

/* --- 内部使用的 SHA1 核心算法 --- */

#define SHA1_ROL(value, bits) (((value) << (bits)) | ((value) >> (32 - (bits))))

#define SHA1_BLK(i) (block[i&15] = SHA1_ROL(block[(i+13)&15] ^ block[(i+8)&15] ^ \
    block[(i+2)&15] ^ block[i&15],1))

#define SHA1_R0(v,w,x,y,z,i) z+=((w&(x^y))^y)+block[i]+0x5A827999+SHA1_ROL(v,5);w=SHA1_ROL(w,30);
#define SHA1_R1(v,w,x,y,z,i) z+=((w&(x^y))^y)+SHA1_BLK(i)+0x5A827999+SHA1_ROL(v,5);w=SHA1_ROL(w,30);
#define SHA1_R2(v,w,x,y,z,i) z+=(w^x^y)+SHA1_BLK(i)+0x6ED9EBA1+SHA1_ROL(v,5);w=SHA1_ROL(w,30);
#define SHA1_R3(v,w,x,y,z,i) z+=(((w|x)&y)|(w&x))+SHA1_BLK(i)+0x8F1BBCDC+SHA1_ROL(v,5);w=SHA1_ROL(w,30);
#define SHA1_R4(v,w,x,y,z,i) z+=(w^x^y)+SHA1_BLK(i)+0xCA62C1D6+SHA1_ROL(v,5);w=SHA1_ROL(w,30);

static void sha1_transform(uint32_t state[5], const unsigned char buffer[64])
{
    uint32_t a, b, c, d, e, block[16];
    memcpy(block, buffer, 64);
    
    // 大端序处理，STM32是小端序，需要转换
    for (int i = 0; i < 16; i++) {
        unsigned char *p = (unsigned char *)&block[i];
        uint32_t t = (p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
        block[i] = t;
    }

    a = state[0]; b = state[1]; c = state[2]; d = state[3]; e = state[4];

    SHA1_R0(a,b,c,d,e, 0); SHA1_R0(a,b,c,d,e, 1); SHA1_R0(a,b,c,d,e, 2); SHA1_R0(a,b,c,d,e, 3);
    SHA1_R0(a,b,c,d,e, 4); SHA1_R0(a,b,c,d,e, 5); SHA1_R0(a,b,c,d,e, 6); SHA1_R0(a,b,c,d,e, 7);
    SHA1_R0(a,b,c,d,e, 8); SHA1_R0(a,b,c,d,e, 9); SHA1_R0(a,b,c,d,e,10); SHA1_R0(a,b,c,d,e,11);
    SHA1_R0(a,b,c,d,e,12); SHA1_R0(a,b,c,d,e,13); SHA1_R0(a,b,c,d,e,14); SHA1_R0(a,b,c,d,e,15);
    SHA1_R1(a,b,c,d,e,16); SHA1_R1(a,b,c,d,e,17); SHA1_R1(a,b,c,d,e,18); SHA1_R1(a,b,c,d,e,19);
    SHA1_R2(a,b,c,d,e,20); SHA1_R2(a,b,c,d,e,21); SHA1_R2(a,b,c,d,e,22); SHA1_R2(a,b,c,d,e,23);
    SHA1_R2(a,b,c,d,e,24); SHA1_R2(a,b,c,d,e,25); SHA1_R2(a,b,c,d,e,26); SHA1_R2(a,b,c,d,e,27);
    SHA1_R2(a,b,c,d,e,28); SHA1_R2(a,b,c,d,e,29); SHA1_R2(a,b,c,d,e,30); SHA1_R2(a,b,c,d,e,31);
    SHA1_R2(a,b,c,d,e,32); SHA1_R2(a,b,c,d,e,33); SHA1_R2(a,b,c,d,e,34); SHA1_R2(a,b,c,d,e,35);
    SHA1_R2(a,b,c,d,e,36); SHA1_R2(a,b,c,d,e,37); SHA1_R2(a,b,c,d,e,38); SHA1_R2(a,b,c,d,e,39);
    SHA1_R3(a,b,c,d,e,40); SHA1_R3(a,b,c,d,e,41); SHA1_R3(a,b,c,d,e,42); SHA1_R3(a,b,c,d,e,43);
    SHA1_R3(a,b,c,d,e,44); SHA1_R3(a,b,c,d,e,45); SHA1_R3(a,b,c,d,e,46); SHA1_R3(a,b,c,d,e,47);
    SHA1_R3(a,b,c,d,e,48); SHA1_R3(a,b,c,d,e,49); SHA1_R3(a,b,c,d,e,50); SHA1_R3(a,b,c,d,e,51);
    SHA1_R3(a,b,c,d,e,52); SHA1_R3(a,b,c,d,e,53); SHA1_R3(a,b,c,d,e,54); SHA1_R3(a,b,c,d,e,55);
    SHA1_R3(a,b,c,d,e,56); SHA1_R3(a,b,c,d,e,57); SHA1_R3(a,b,c,d,e,58); SHA1_R3(a,b,c,d,e,59);
    SHA1_R4(a,b,c,d,e,60); SHA1_R4(a,b,c,d,e,61); SHA1_R4(a,b,c,d,e,62); SHA1_R4(a,b,c,d,e,63);
    SHA1_R4(a,b,c,d,e,64); SHA1_R4(a,b,c,d,e,65); SHA1_R4(a,b,c,d,e,66); SHA1_R4(a,b,c,d,e,67);
    SHA1_R4(a,b,c,d,e,68); SHA1_R4(a,b,c,d,e,69); SHA1_R4(a,b,c,d,e,70); SHA1_R4(a,b,c,d,e,71);
    SHA1_R4(a,b,c,d,e,72); SHA1_R4(a,b,c,d,e,73); SHA1_R4(a,b,c,d,e,74); SHA1_R4(a,b,c,d,e,75);
    SHA1_R4(a,b,c,d,e,76); SHA1_R4(a,b,c,d,e,77); SHA1_R4(a,b,c,d,e,78); SHA1_R4(a,b,c,d,e,79);

    state[0] += a; state[1] += b; state[2] += c; state[3] += d; state[4] += e;
}

static void sha1_init(sha1_context_t *context)
{
    context->state[0] = 0x67452301;
    context->state[1] = 0xEFCDAB89;
    context->state[2] = 0x98BADCFE;
    context->state[3] = 0x10325476;
    context->state[4] = 0xC3D2E1F0;
    context->count[0] = context->count[1] = 0;
}

static void sha1_update(sha1_context_t *context, const unsigned char *data, uint32_t len)
{
    uint32_t i, j;
    j = (context->count[0] >> 3) & 63;
    if ((context->count[0] += len << 3) < (len << 3)) context->count[1]++;
    context->count[1] += (len >> 29);
    if ((j + len) > 63) {
        memcpy(&context->buffer[j], data, (i = 64 - j));
        sha1_transform(context->state, context->buffer);
        for (; i + 63 < len; i += 64) sha1_transform(context->state, &data[i]);
        j = 0;
    }
    else i = 0;
    memcpy(&context->buffer[j], &data[i], len - i);
}

static void sha1_final(unsigned char digest[20], sha1_context_t *context)
{
    uint32_t i;
    unsigned char finalcount[8];
    for (i = 0; i < 8; i++) {
        finalcount[i] = (unsigned char)((context->count[(i >= 4 ? 0 : 1)] >> ((3 - (i & 3)) * 8)) & 255);
    }
    sha1_update(context, (unsigned char *)"\200", 1);
    while ((context->count[0] & 504) != 448) {
        sha1_update(context, (unsigned char *)"\0", 1);
    }
    sha1_update(context, finalcount, 8);
    for (i = 0; i < 20; i++) {
        digest[i] = (unsigned char)((context->state[i >> 2] >> ((3 - (i & 3)) * 8)) & 255);
    }
    memset(context->buffer, 0, 64);
    memset(context->state, 0, 20);
    memset(context->count, 0, 8);
    memset(&finalcount, 0, 8);
}

/* --- HMAC-SHA1 外部接口实现 --- */

/**
 * @brief 使用 HMAC-SHA1 算法计算哈希值
 * @param key: 密钥 (阿里云 DeviceSecret)
 * @param key_len: 密钥长度
 * @param text: 要加密的内容 (阿里云 clientId+deviceName+...)
 * @param text_len: 内容长度
 * @param hmac: 输出结果缓冲区 (至少 20 字节)
 */
void hmac_sha1(unsigned char *key, int key_len, unsigned char *text, int text_len, unsigned char *hmac)
{
    sha1_context_t context;
    unsigned char k_ipad[65];
    unsigned char k_opad[65];
    unsigned char tk[20];
    int i;

    if (key_len > 64) {
        sha1_context_t tctx;
        sha1_init(&tctx);
        sha1_update(&tctx, key, key_len);
        sha1_final(tk, &tctx);
        key = tk;
        key_len = 20;
    }

    memset(k_ipad, 0, sizeof(k_ipad));
    memset(k_opad, 0, sizeof(k_opad));
    memcpy(k_ipad, key, key_len);
    memcpy(k_opad, key, key_len);

    for (i = 0; i < 64; i++) {
        k_ipad[i] ^= 0x36;
        k_opad[i] ^= 0x5c;
    }

    sha1_init(&context);
    sha1_update(&context, k_ipad, 64);
    sha1_update(&context, text, text_len);
    sha1_final(hmac, &context);

    sha1_init(&context);
    sha1_update(&context, k_opad, 64);
    sha1_update(&context, hmac, 20);
    sha1_final(hmac, &context);
}

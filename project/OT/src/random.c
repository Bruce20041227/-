#include "random.h"
#include <stdio.h>
#include <time.h>
#include <stdlib.h>

// 外部日志函数指针（由sm2模块提供）
extern int (*sm2_log_printf)(const char* format, ...);

// 宏定义，用于重定向printf
#define printf sm2_log_printf

#ifdef _WIN32
#include <windows.h>
#include <wincrypt.h>
static HCRYPTPROV hCryptProv = 0;
#else
#include <fcntl.h>
#include <unistd.h>
static int urandom_fd = -1;
#endif

// 随机数生成器初始化
void random_init() {
#ifdef _WIN32
    if (!CryptAcquireContext(&hCryptProv, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
        printf("WARNING: Cannot acquire Windows crypto context, using pseudo-random\n");
        srand((unsigned int)time(NULL));
        hCryptProv = 0;
    }
#else
    urandom_fd = open("/dev/urandom", O_RDONLY);
    if (urandom_fd == -1) {
        printf("WARNING: Cannot open /dev/urandom, using pseudo-random\n");
        srand((unsigned int)time(NULL));
    }
#endif
    printf("Random number generator initialized\n");
}

// 生成指定字节长度的随机数据
void random_bytes(uint8_t* buffer, size_t len) {
    if (!buffer || len == 0) return;
    
#ifdef _WIN32
    if (hCryptProv != 0) {
        if (CryptGenRandom(hCryptProv, (DWORD)len, buffer)) {
            return;
        }
    }
    for (size_t i = 0; i < len; i++) {
        buffer[i] = rand() & 0xFF;
    }
#else
    if (urandom_fd != -1) {
        ssize_t result = read(urandom_fd, buffer, len);
        if (result == (ssize_t)len) {
            return;
        }
    }
    for (size_t i = 0; i < len; i++) {
        buffer[i] = rand() & 0xFF;
    }
#endif
}

// 生成范围在 [1, max-1] 的随机BigNum
void random_bignum_range(BigNum* result, const BigNum* max) {
    if (!result || !max) return;
    
    BigNum* one = bn_create(8);
    BigNum* max_minus_1 = bn_create(8);
    bn_set_one(one);
    bn_sub(max_minus_1, max, one);
    
    uint8_t random_data[32];
    int attempts = 0;
    const int MAX_ATTEMPTS = 100;
    
    do {
        random_bytes(random_data, 32);
        
        char hex_str[65];
        for (int i = 0; i < 32; i++) {
            sprintf(hex_str + i*2, "%02x", random_data[i]);
        }
        hex_str[64] = '\0';
        
        bn_set_hex(result, hex_str);
        attempts++;
        
    } while ((bn_cmp(result, one) < 0 || bn_cmp(result, max_minus_1) > 0) && 
             attempts < MAX_ATTEMPTS);
    
    if (attempts >= MAX_ATTEMPTS) {
        bn_set_hex(result, "123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0");
        while (bn_cmp(result, max_minus_1) > 0) {
            bn_div(result, result, one, result); // 简单的缩小操作
            bn_add(result, result, one);
        }
    }
    
    bn_destroy(one);
    bn_destroy(max_minus_1);
}

// 生成256位随机BigNum (用于SM2私钥)
void random_bignum_256(BigNum* result) {
    if (!result) return;
    
    uint8_t random_data[32];
    random_bytes(random_data, 32);
    
    random_data[0] |= 0x80;
    
    char hex_str[65];
    for (int i = 0; i < 32; i++) {
        sprintf(hex_str + i*2, "%02x", random_data[i]);
    }
    hex_str[64] = '\0';
    
    bn_set_hex(result, hex_str);
}

// 生成SM2签名用的随机数k (范围在 [1, n-1])
void generate_sm2_k(BigNum* k, const BigNum* n) {
    printf("Generating SM2 signing random k...\n");
    random_bignum_range(k, n);
    printf("Random k: ");
    bn_print_hex(k);
    printf("\n");
}
#ifndef BN_H
#define BN_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

// 大数结构体定义
typedef struct {
    uint32_t* data;  // 存储大数的数组（小端序）
    size_t size;     // 数组长度（32位字的数量）
} BigNum;

// 基本操作函数
BigNum* bn_create(size_t size);
void bn_destroy(BigNum* bn);
void bn_copy(BigNum* dst, const BigNum* src);

// 设置和检查函数
void bn_set_zero(BigNum* bn);
void bn_set_one(BigNum* bn);
int bn_is_zero(const BigNum* bn);

// 比较函数
int bn_cmp(const BigNum* a, const BigNum* b);

// 转换函数
void bn_from_hex(BigNum* bn, const char* hex);
void bn_set_hex(BigNum* bn, const char* hex);
void bn_to_hex(const BigNum* bn, char* hex, size_t hex_size);
void bn_print_hex(const BigNum* bn);
void bn_from_32_to_8(BigNum* bn32, uint8_t* bn8, size_t bn8_size);

// 基本算术运算
void bn_add(BigNum* result, const BigNum* a, const BigNum* b);
void bn_sub(BigNum* result, const BigNum* a, const BigNum* b);
void bn_lshift1(BigNum* a);
void bn_rshift1(BigNum* a);
int bn_div(BigNum* quotient, BigNum* remainder, const BigNum* a, const BigNum* b);

// 模运算
int bn_mod_add(BigNum* result, const BigNum* a, const BigNum* b, const BigNum* mod);
int bn_mod_sub(BigNum* result, const BigNum* a, const BigNum* b, const BigNum* mod);
int bn_mod_mul(BigNum* result, const BigNum* a, const BigNum* b, const BigNum* mod);
int bn_mod_div(BigNum* quotient, BigNum* remainder, const BigNum* a, const BigNum* mod);
int mod_inverse(BigNum* result, const BigNum* a, const BigNum* mod);

#endif // BN_H

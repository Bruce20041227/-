#ifndef RANDOM_H
#define RANDOM_H

#include "bn.h"
#include <stdint.h>

// 随机数生成器初始化
void random_init();

// 生成指定字节长度的随机数据
void random_bytes(uint8_t* buffer, size_t len);

// 生成范围在 [1, max-1] 的随机BigNum
void random_bignum_range(BigNum* result, const BigNum* max);

// 生成256位随机BigNum (用于SM2私钥)
void random_bignum_256(BigNum* result);

// 生成SM2签名用的随机数k (范围在 [1, n-1])
void generate_sm2_k(BigNum* k, const BigNum* n);

#endif // RANDOM_H
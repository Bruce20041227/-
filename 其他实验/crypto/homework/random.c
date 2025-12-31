//生成随机数，生成种子，然后用种子生成随机数，需要用序列变换让种子更随机一些
//光时间不够，代码会在一秒钟内多次运行，产生相同随机数
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "bn.h"
#include "sm2.h"
void gen_random (BigNum* bn, size_t len, SM2_Params* params) {
    size_t bn_size = bn->size * sizeof(uint32_t);
    if (len > bn_size) len = bn_size;
    uint8_t* random_bytes = (uint8_t*)malloc(len);
    srand((unsigned int)time(NULL));
    for (size_t i = 0; i < len; i++) {
        random_bytes[i] = rand() % 256;
    }
    //简单的序列变换
    for (size_t i = 0; i < len; i++) {
        random_bytes[i] ^= (uint8_t)(i * 31 + 17);
    }
    //将生成的随机数转换为大数
    for (size_t i = 0; i < bn->size; i++) {
        bn->data[i] = 0;
    }
    for (size_t i = 0; i < len; i++) {
        size_t byte_index = i;
        size_t word_index = byte_index / 4;
        size_t byte_offset = byte_index % 4;
        if (word_index < bn->size) {
            bn->data[word_index] |= ((uint32_t)random_bytes[i] << (8 * byte_offset));
        }
    }

    free(random_bytes);
    BigNum* one = bn_create(8);
    bn_set_one(one);
    BigNum* n_minus_one = bn_create(8);
    bn_mod_sub(n_minus_one, params->n, one, params->n);
    bn_mod_div(NULL, bn, bn, n_minus_one);
    bn_destroy(one);
    bn_destroy(n_minus_one);
}

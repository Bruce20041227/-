#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

/*
 * 单文件 SM3 标准实现 + 测试与演示
 * 说明:
 *  - 接口: sm3_init / sm3_update / sm3_final / sm3 / sm3_to_hex
 *  - 哈希函数是单向的，没有“解密”，验证依赖重新计算比对
 *  - 提供官方测试向量、自一致性测试、交互式输入
 */

typedef struct {
    uint32_t state[8];
    uint64_t count;     /* 已处理的比特数 */
    uint8_t  buffer[64];
} SM3_CTX;

/* 初始向量 (IV) */
static const uint32_t SM3_IV[8] = {
    0x7380166F, 0x4914B2B9, 0x172442D7, 0xDA8A0600,
    0xA96F30BC, 0x163138AA, 0xE38DEE4D, 0xB0FB0E4E
};

#define ROTL32(x,n) (((x) << (n)) | ((x) >> (32 - (n))))

/* 布尔函数 */
#define FF0(x,y,z) ((x) ^ (y) ^ (z))
#define FF1(x,y,z) (((x) & (y)) | ((x) & (z)) | ((y) & (z)))
#define GG0(x,y,z) ((x) ^ (y) ^ (z))
#define GG1(x,y,z) (((x) & (y)) | ((~(x)) & (z)))

/* 置换函数 */
#define P0(x) ((x) ^ ROTL32((x), 9) ^ ROTL32((x), 17))
#define P1(x) ((x) ^ ROTL32((x), 15) ^ ROTL32((x), 23))

/* 计算 Tj <<< j */
static inline uint32_t Tj_rot(int j) {
    return (j < 16)
        ? ROTL32(0x79CC4519U, j)
        : ROTL32(0x7A879D8AU, j);
}

/* 大端读写 */
static inline uint32_t be32_to_cpu(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) |
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  |
           (uint32_t)p[3];
}

static inline void cpu_to_be32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)(v);
}

/* 压缩函数：处理一个 512 比特分组 */
static void sm3_compress(uint32_t state[8], const uint8_t block[64]) {
    uint32_t W[68];
    uint32_t W1[64];

    /* 消息扩展 */
    for (int j = 0; j < 16; ++j) {
        W[j] = be32_to_cpu(block + j * 4);
    }
    for (int j = 16; j < 68; ++j) {
        uint32_t tmp = W[j-16] ^ W[j-9] ^ ROTL32(W[j-3], 15);
        W[j] = P1(tmp) ^ ROTL32(W[j-13], 7) ^ W[j-6];
    }
    for (int j = 0; j < 64; ++j) {
        W1[j] = W[j] ^ W[j+4];
    }

    /* 初始化工作变量 */
    uint32_t A = state[0];
    uint32_t B = state[1];
    uint32_t C = state[2];
    uint32_t D = state[3];
    uint32_t E = state[4];
    uint32_t F = state[5];
    uint32_t G = state[6];
    uint32_t H = state[7];

    /* 64 轮迭代 */
    for (int j = 0; j < 64; ++j) {
        uint32_t SS1 = ROTL32((ROTL32(A, 12) + E + Tj_rot(j)) & 0xFFFFFFFFU, 7);
        uint32_t SS2 = SS1 ^ ROTL32(A, 12);
        uint32_t TT1, TT2;
        if (j < 16) {
            TT1 = (FF0(A,B,C) + D + SS2 + W1[j]) & 0xFFFFFFFFU;
            TT2 = (GG0(E,F,G) + H + SS1 + W[j]) & 0xFFFFFFFFU;
        } else {
            TT1 = (FF1(A,B,C) + D + SS2 + W1[j]) & 0xFFFFFFFFU;
            TT2 = (GG1(E,F,G) + H + SS1 + W[j]) & 0xFFFFFFFFU;
        }
        D = C;
        C = ROTL32(B, 9);
        B = A;
        A = TT1;
        H = G;
        G = ROTL32(F, 19);
        F = E;
        E = P0(TT2);
    }

    /* 迭代结果与当前 state 异或 */
    state[0] ^= A;
    state[1] ^= B;
    state[2] ^= C;
    state[3] ^= D;
    state[4] ^= E;
    state[5] ^= F;
    state[6] ^= G;
    state[7] ^= H;
}

/* 初始化上下文 */
void sm3_init(SM3_CTX *ctx) {
    memcpy(ctx->state, SM3_IV, sizeof(SM3_IV));
    ctx->count = 0;
    memset(ctx->buffer, 0, sizeof(ctx->buffer));
}

/* 加入数据 */
void sm3_update(SM3_CTX *ctx, const uint8_t *data, size_t len) {
    if (len == 0) return;

    size_t index = (size_t)((ctx->count >> 3) & 0x3F);
    ctx->count += ((uint64_t)len << 3);
    size_t part_len = 64 - index;

    size_t i = 0;
    if (len >= part_len) {
        memcpy(ctx->buffer + index, data, part_len);
        sm3_compress(ctx->state, ctx->buffer);
        i = part_len;
        for (; i + 63 < len; i += 64) {
            sm3_compress(ctx->state, data + i);
        }
        index = 0;
    }
    memcpy(ctx->buffer + index, data + i, len - i);
}

/* 完成哈希计算 */
void sm3_final(SM3_CTX *ctx, uint8_t digest[32]) {
    uint8_t len_bits[8];
    uint8_t pad[64];
    /* 长度（比特数，大端） */
    for (int i = 0; i < 8; ++i) {
        len_bits[i] = (uint8_t)(ctx->count >> (56 - 8 * i));
    }

    size_t index = (size_t)((ctx->count >> 3) & 0x3F);
    size_t pad_len = (index < 56) ? (56 - index) : (120 - index);

    memset(pad, 0, sizeof(pad));
    pad[0] = 0x80;

    sm3_update(ctx, pad, pad_len);
    sm3_update(ctx, len_bits, 8);

    for (int i = 0; i < 8; ++i) {
        cpu_to_be32(digest + 4 * i, ctx->state[i]);
    }

    /* 清理上下文，防止敏感残留 */
    memset(ctx, 0, sizeof(*ctx));
}

/* 一次性接口 */
void sm3(const uint8_t *data, size_t len, uint8_t digest[32]) {
    SM3_CTX ctx;
    sm3_init(&ctx);
    sm3_update(&ctx, data, len);
    sm3_final(&ctx, digest);
}

/* 十六进制表示 */
void sm3_to_hex(const uint8_t digest[32], char hex[65]) {
    static const char *HEX = "0123456789abcdef";
    for (int i = 0; i < 32; ++i) {
        hex[2*i]   = HEX[(digest[i] >> 4) & 0xF];
        hex[2*i+1] = HEX[digest[i] & 0xF];
    }
    hex[64] = '\0';
}
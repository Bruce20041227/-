#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* PC-1置换表 (0-based) */
static const int PC_1[56] = {
    56,48,40,32,24,16,8,0,57,49,41,33,25,17,9,1,
    58,50,42,34,26,18,10,2,59,51,43,35,62,54,46,38,
    30,22,14,6,61,53,45,37,29,21,13,5,60,52,44,36,
    28,20,12,4,27,19,11,3
};

/* PC-2置换表 (0-based) */
static const int PC_2[48] = {
    13,16,10,23,0,4,2,27,14,5,20,9,22,18,11,3,25,7,
    15,6,26,19,12,1,40,51,30,36,46,54,29,39,50,44,
    32,47,43,48,38,55,33,52,45,41,49,35,28,31
};

/* 初始置换表IP (0-based) */
static const int IP_Table[64] = {
    57,49,41,33,25,17,9,1,59,51,43,35,27,19,11,3,
    61,53,45,37,29,21,13,5,63,55,47,39,31,23,15,7,
    56,48,40,32,24,16,8,0,58,50,42,34,26,18,10,2,
    60,52,44,36,28,20,12,4,62,54,46,38,30,22,14,6
};

/* 逆初始置换表IP^-1 (0-based) */
static const int IP_1_Table[64] = {
    39,7,47,15,55,23,63,31,38,6,46,14,54,22,62,30,
    37,5,45,13,53,21,61,29,36,4,44,12,52,20,60,28,
    35,3,43,11,51,19,59,27,34,2,42,10,50,18,58,26,
    33,1,41,9,49,17,57,25,32,0,40,8,48,16,56,24
};

/* E 扩展置换表 (0-based) */
static const int E_Table[48] = {
    31,0,1,2,3,4, 3,4,5,6,7,8, 7,8,9,10,11,12,
    11,12,13,14,15,16, 15,16,17,18,19,20, 19,20,21,22,23,24,
    23,24,25,26,27,28, 27,28,29,30,31,0
};

/* P 置换表 (0-based) */
static const int P_Table[32] = {
    15,6,19,20,28,11,27,16,0,14,22,25,4,17,30,9,
    1,7,23,13,31,26,2,8,18,12,29,5,21,10,3,24
};

/* 标准 8 个 S 盒 */
static const int S[8][4][16] = {
{ /* S1 */
  {14,4,13,1,2,15,11,8,3,10,6,12,5,9,0,7},
  {0,15,7,4,14,2,13,1,10,6,12,11,9,5,3,8},
  {4,1,14,8,13,6,2,11,15,12,9,7,3,10,5,0},
  {15,12,8,2,4,9,1,7,5,11,3,14,10,0,6,13}
},
{ /* S2 */
  {15,1,8,14,6,11,3,4,9,7,2,13,12,0,5,10},
  {3,13,4,7,15,2,8,14,12,0,1,10,6,9,11,5},
  {0,14,7,11,10,4,13,1,5,8,12,6,9,3,2,15},
  {13,8,10,1,3,15,4,2,11,6,7,12,0,5,14,9}
},
{ /* S3 */
  {10,0,9,14,6,3,15,5,1,13,12,7,11,4,2,8},
  {13,7,0,9,3,4,6,10,2,8,5,14,12,11,15,1},
  {13,6,4,9,8,15,3,0,11,1,2,12,5,10,14,7},
  {1,10,13,0,6,9,8,7,4,15,14,3,11,5,2,12}
},
{ /* S4 */
  {7,13,14,3,0,6,9,10,1,2,8,5,11,12,4,15},
  {13,8,11,5,6,15,0,3,4,7,2,12,1,10,14,9},
  {10,6,9,0,12,11,7,13,15,1,3,14,5,2,8,4},
  {3,15,0,6,10,1,13,8,9,4,5,11,12,7,2,14}
},
{ /* S5 */
  {2,12,4,1,7,10,11,6,8,5,3,15,13,0,14,9},
  {14,11,2,12,4,7,13,1,5,0,15,10,3,9,8,6},
  {4,2,1,11,10,13,7,8,15,9,12,5,6,3,0,14},
  {11,8,12,7,1,14,2,13,6,15,0,9,10,4,5,3}
},
{ /* S6 */
  {12,1,10,15,9,2,6,8,0,13,3,4,14,7,5,11},
  {10,15,4,2,7,12,9,5,6,1,13,14,0,11,3,8},
  {9,14,15,5,2,8,12,3,7,0,4,10,1,13,11,6},
  {4,3,2,12,9,5,15,10,11,14,1,7,6,0,8,13}
},
{ /* S7 */
  {4,11,2,14,15,0,8,13,3,12,9,7,5,10,6,1},
  {13,0,11,7,4,9,1,10,14,3,5,12,2,15,8,6},
  {1,4,11,13,12,3,7,14,10,15,6,8,0,5,9,2},
  {6,11,13,8,1,4,10,7,9,5,0,15,14,2,3,12}
},
{ /* S8 */
  {13,2,8,4,6,15,11,1,10,9,3,14,5,0,12,7},
  {1,15,13,8,10,3,7,4,12,5,6,11,0,14,9,2},
  {7,11,4,1,9,12,14,2,0,6,10,13,15,3,5,8},
  {2,1,14,7,4,10,8,13,15,12,9,0,3,5,6,11}
}
};

/* 每轮左移的位数 */
static const int MOVE_TIMES[16] = {1,1,2,2,2,2,2,2,1,2,2,2,2,2,2,1};

static inline uint32_t rotl28(uint32_t x, int s) {
    x &= 0x0FFFFFFF;
    return ((x << s) | (x >> (28 - s))) & 0x0FFFFFFF;
}

void GenerateSubkeys(const uint8_t key[8], uint8_t subkeys[16][6]) {
    uint64_t key64 = 0;
    for (int i = 0; i < 8; i++) key64 = (key64 << 8) | key[i];

    uint64_t key56 = 0;
    for (int i = 0; i < 56; i++) {
        uint64_t b = (key64 >> (63 - PC_1[i])) & 1ULL;
        key56 = (key56 << 1) | b;
    }

    uint32_t C = (uint32_t)((key56 >> 28) & 0x0FFFFFFF);
    uint32_t D = (uint32_t)(key56 & 0x0FFFFFFF);

    for (int i = 0; i < 16; i++) {
        C = rotl28(C, MOVE_TIMES[i]);
        D = rotl28(D, MOVE_TIMES[i]);

        uint64_t CD = (((uint64_t)C) << 28) | D;
        uint64_t K = 0;
        for (int j = 0; j < 48; j++) {
            uint64_t b = (CD >> (55 - PC_2[j])) & 1ULL;
            K = (K << 1) | b;
        }
        for (int k = 0; k < 6; k++) subkeys[i][k] = (K >> (40 - 8 * k)) & 0xFF;
    }
}

void IP(uint8_t c[8], uint32_t *L, uint32_t *R) {
    uint8_t out[8] = {0};
    for (int i = 0; i < 64; i++) {
        int pos = IP_Table[i];
        int srcByte = pos / 8;
        int srcBit = 7 - (pos % 8);
        uint8_t bit = (c[srcByte] >> srcBit) & 1;
        int dstByte = i / 8;
        int dstBit = 7 - (i % 8);
        out[dstByte] |= (bit << dstBit);
    }
    *L = ((uint32_t)out[0] << 24) | ((uint32_t)out[1] << 16) | ((uint32_t)out[2] << 8) | out[3];
    *R = ((uint32_t)out[4] << 24) | ((uint32_t)out[5] << 16) | ((uint32_t)out[6] << 8) | out[7];
}

uint32_t F_func(uint32_t R, uint8_t subkey[6]) {
    uint64_t Eout = 0;
    for (int i = 0; i < 48; i++) {
        int bitpos = E_Table[i];
        uint32_t bit = (R >> (31 - bitpos)) & 1;
        Eout = (Eout << 1) | bit;
    }

    uint64_t K48 = 0;
    for (int i = 0; i < 6; i++) K48 = (K48 << 8) | subkey[i];

    uint64_t X = Eout ^ K48;
    uint32_t S_out = 0;
    for (int i = 0; i < 8; i++) {
        uint8_t six = (X >> (42 - 6 * i)) & 0x3F;
        int row = ((six & 0x20) >> 4) | (six & 0x1);
        int col = (six >> 1) & 0x0F;
        uint32_t val = S[i][row][col] & 0x0F;
        S_out = (S_out << 4) | val;
    }

    uint32_t Pout = 0;
    for (int i = 0; i < 32; i++) {
        int pos = P_Table[i];
        uint32_t bit = (S_out >> (31 - pos)) & 1;
        Pout = (Pout << 1) | bit;
    }
    return Pout;
}

/* 逆初始置换 IP^-1：修正后实现（out[i] = in[ IP_1_Table[i] ]） */
void IP_inverse(uint8_t inout[8]) {
    uint8_t temp[8] = {0};
    for (int i = 0; i < 64; i++) {
        int srcPos = IP_1_Table[i]; /* 从输入的 srcPos 读取，放到输出的第 i 位 */
        int srcByte = srcPos / 8;
        int srcBit = 7 - (srcPos % 8);
        uint8_t bit = (inout[srcByte] >> srcBit) & 1;
        int dstByte = i / 8;
        int dstBit = 7 - (i % 8);
        temp[dstByte] |= (bit << dstBit);
    }
    memcpy(inout, temp, 8);
}

/* 用子密钥数组对一个 8 字节块进行 DES 加密（ECB 单块） */
void des_encrypt_block(const uint8_t in[8], uint8_t out[8], uint8_t subkeys[16][6]) {
    uint32_t L, R;
    uint8_t block[8];
    memcpy(block, in, 8);
    IP(block, &L, &R);
    for (int i = 0; i < 16; i++) {
        uint32_t temp = R;
        uint32_t f = F_func(R, subkeys[i]);
        R = L ^ f;
        L = temp;
    }

    uint8_t preout[8];
    /* 注意：此处按标准 DES 结果应该是 R||L（先 R，再 L） */
    preout[0] = (R >> 24) & 0xFF;
    preout[1] = (R >> 16) & 0xFF;
    preout[2] = (R >> 8) & 0xFF;
    preout[3] = R & 0xFF;
    preout[4] = (L >> 24) & 0xFF;
    preout[5] = (L >> 16) & 0xFF;
    preout[6] = (L >> 8) & 0xFF;
    preout[7] = L & 0xFF;

    memcpy(out, preout, 8);
    IP_inverse(out);
}

void des_decrypt_block(const uint8_t in[8], uint8_t out[8], uint8_t subkeys[16][6]) {
    uint32_t L, R;
    uint8_t block[8];
    memcpy(block, in, 8);
    IP(block, &L, &R);
    for (int i = 0; i < 16; i++) {
        uint32_t temp = R;
        uint32_t f = F_func(R, subkeys[15-i]);
        R = L ^ f;
        L = temp;
    }

    uint8_t preout[8];
    /* 注意：此处按标准 DES 结果应该是 R||L（先 R，再 L） */
    preout[0] = (R >> 24) & 0xFF;
    preout[1] = (R >> 16) & 0xFF;
    preout[2] = (R >> 8) & 0xFF;
    preout[3] = R & 0xFF;
    preout[4] = (L >> 24) & 0xFF;
    preout[5] = (L >> 16) & 0xFF;
    preout[6] = (L >> 8) & 0xFF;
    preout[7] = L & 0xFF;

    memcpy(out, preout, 8);
    IP_inverse(out);
}

/* 输出子密钥（测试） */
void print_subkeys(uint8_t subkeys[16][6]) {
    for (int i = 0; i < 16; i++) {
        printf("K%2d: ", i + 1);
        for (int j = 0; j < 6; j++) printf("%02X ", subkeys[i][j]);
        printf("\n");
    }
}

/* 测试 main（使用标准测试向量） 
密文：0x05cd4e9311ed3aae密钥：0x3132333435363738*/
int main() {
    
    uint8_t key[8] = {0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38};
    uint8_t subkeys[16][6] = {0};
    GenerateSubkeys(key, subkeys);
    printf("\nkey:");
    for (int i = 0; i < 8; i++) printf("%02X ", key[i]);
    printf("\n");
    
    print_subkeys(subkeys);

    uint8_t ciphertext[8] = {0x05, 0xcd, 0x4e, 0x93, 0x11, 0xed, 0x3a, 0xae};
    uint8_t decrypt_text[8] = {0};
    des_decrypt_block(ciphertext, decrypt_text, subkeys);

    printf("\n------->\nCipher: ");
    for (int i = 0; i < 8; i++) printf("%02X ", ciphertext[i]);
    printf("\n------->\ndecrypt: ");
    for (int i = 0; i < 8; i++) printf("%02X ", decrypt_text[i]);
    printf("\n------->\ndecrypt(ASCII): ");
    for (int i = 0; i < 8; i++) printf("%c", decrypt_text[i]);
    printf("\n");
    return 0;
}

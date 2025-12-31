#ifndef SM2_FILE_H
#define SM2_FILE_H

#include "sm2.h"

// 文件路径定义
#define DOC_TO_SIGN "doc_to_sign.txt"
#define DOC_TO_VER "doc_to_ver.txt"
#define SIG_FILE_1 "sig1.dat"
#define SIG_FILE_2 "sig2.dat"

// 签名文件结构
typedef struct {
    char sender_id[256];
    uint8_t public_key_x[32];  // 公钥x坐标（32字节）
    uint8_t public_key_y[32];  // 公钥y坐标（32字节）
    uint8_t sig_r[32];         // 签名r（32字节）
    uint8_t sig_s[32];         // 签名s（32字节）
} SignatureFile;

// 从文件读取消息
int read_message_from_file(const char* filename, uint8_t** message, size_t* msg_len);

// 将签名写入文件
int write_signature_to_file(const char* filename, const msg_convert* msg);

// 从文件读取签名
int read_signature_from_file(const char* filename, msg_convert* msg);

// BigNum与字节数组转换
void bignum_to_bytes(const BigNum* bn, uint8_t* bytes);
void bytes_to_bignum(BigNum* bn, const uint8_t* bytes);

// 文件操作测试函数
void test_sm2_file_operations();

#endif // SM2_FILE_H

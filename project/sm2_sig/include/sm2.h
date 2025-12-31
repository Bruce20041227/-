#ifndef SM2_H
#define SM2_H

#include "bn.h"
#include "EC.h"
#include "random.h"
#include <stdint.h>

// 日志输出函数指针（默认为printf）
extern int (*sm2_log_printf)(const char* format, ...);

// SM3哈希函数声明
void sm3(const uint8_t *data, size_t len, uint8_t digest[32]);

// SM2椭圆曲线标准参数 (正确版本)
// 素域 GF(p) 的模数 p (256位)
#define SM2_P_HEX  "FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF00000000FFFFFFFFFFFFFFFF"
// 椭圆曲线参数 a
#define SM2_A_HEX  "FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF00000000FFFFFFFFFFFFFFFC"
// 椭圆曲线参数 b
#define SM2_B_HEX  "28E9FA9E9D9F5E344D5A9E4BCF6509A7F39789F515AB8F92DDBCBD414D940E93"
// 基点G的阶 n (256位)
#define SM2_N_HEX  "FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFF7203DF6B21C6052B53BBF40939D54123"
// 基点G的x坐标
#define SM2_GX_HEX "32C4AE2C1F1981195F9904466A39C9948FE30BBFF2660BE1715A4589334C74C7"
// 基点G的y坐标
#define SM2_GY_HEX "BC3736A2F4F6779C59BDCEE36B692153D0A9877CC62A474002DF32E52139F0A0"

// SM2密钥对结构
typedef struct {
    BigNum* d;  // 私钥 (1 < d < n-1)
    Point* Q;   // 公钥 Q = d*G
} SM2_KeyPair;

// SM2签名结构
typedef struct {
    BigNum* r; // 签名值r
    BigNum* s; // 签名值s
} SM2_Signature;

// SM2消息传输结构体
typedef struct {
    uint8_t* message;          // 消息内容
    size_t msg_len;           // 消息长度
    char* sender_id;          // 发送者ID
    SM2_Signature signature;  // 数字签名
    Point* public_key;        // 发送者公钥
} msg_convert;

// SM2椭圆曲线全局参数
typedef struct {
    EC_Curve* curve;  // 椭圆曲线参数
} SM2_Context;

// 简化的签名验签函数（用于测试和基础功能）
void calculate_challenge_e(BigNum* e, const uint8_t* message, const uint16_t msg_len, 
                          const EC_Curve* curve, Point* public_key, const char* sender_id);
void sm2_sign(const BigNum* private_key, const BigNum* challenge_e, 
              BigNum* r, BigNum* s, const EC_Curve* curve);
int sm2_verify(const Point* public_key, const BigNum* challenge_e,
               const BigNum* r, const BigNum* s, const EC_Curve* curve);

// 重构的三个主体函数
msg_convert* sm2_sender_A(const uint8_t* message, size_t msg_len, const char* sender_id, 
                         const EC_Curve* curve);
msg_convert* transmission_simulate(msg_convert* message_from_A);
int sm2_receiver_B(msg_convert* message_to_B, const EC_Curve* curve);

// 内存管理函数
msg_convert* create_msg_convert();
void destroy_msg_convert(msg_convert* msg);

// 测试函数
void test_sm2_simple();
void test_sm2_process(); // 新的完整流程测试

#endif // SM2_H


#ifndef OT_H
#define OT_H

#include "bn.h"
#include "EC.h"
#include "random.h"
#include <stdint.h>
#include <stdlib.h>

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


// 发送方的OT状态
typedef struct {
    EC_Curve* curve;        // SM2椭圆曲线
    BigNum* a;              // 发送方的私钥
    Point* A;               // 发送方的公钥 A = a*G
    uint8_t* m0;            // 消息0
    uint8_t* m1;            // 消息1
    size_t msg_len;         // 消息长度
} OT_Sender;

// 接收方的OT状态
typedef struct {
    EC_Curve* curve;        // SM2椭圆曲线
    int choice;             // 选择位 (0 or 1)
    BigNum* b;              // 接收方的私钥
    Point* B;               // 接收方的公钥 B = b*G + choice*A
    uint8_t* received_msg;  // 接收到的消息
    size_t msg_len;         // 消息长度
} OT_Receiver;

// OT协议函数声明

// 初始化发送方
OT_Sender* ot_sender_init(uint8_t* m0, uint8_t* m1, size_t msg_len);

// 初始化接收方 (choice: 0 or 1)
OT_Receiver* ot_receiver_init(int choice);

// 发送方生成公钥 A
void ot_sender_generate_keys(OT_Sender* sender);

// 接收方生成公钥 B (需要发送方的公钥A)
void ot_receiver_generate_keys(OT_Receiver* receiver, Point* sender_A);

// 发送方加密两个消息
void ot_sender_encrypt_messages(OT_Sender* sender, Point* receiver_B, 
                                 uint8_t* encrypted_m0, uint8_t* encrypted_m1);

// 接收方解密选择的消息
void ot_receiver_decrypt_message(OT_Receiver* receiver, Point* sender_A,
                                  uint8_t* encrypted_m0, uint8_t* encrypted_m1);

// 清理函数
void ot_sender_destroy(OT_Sender* sender);
void ot_receiver_destroy(OT_Receiver* receiver);

// 辅助函数: 使用SM4加密/解密
void ot_sm4_encrypt(const uint8_t* key_material, size_t key_len,
                    const uint8_t* plaintext, size_t msg_len, uint8_t* ciphertext);
void ot_sm4_decrypt(const uint8_t* key_material, size_t key_len,
                    const uint8_t* ciphertext, size_t msg_len, uint8_t* plaintext);

#endif // OT_H

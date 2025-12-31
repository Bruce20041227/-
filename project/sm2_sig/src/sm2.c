#include "sm2.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

void sm3(const uint8_t *data, size_t len, uint8_t digest[32]);

// 日志输出函数指针（默认为printf）
int (*sm2_log_printf)(const char* format, ...) = printf;

// 宏定义，用于替换printf
#define printf sm2_log_printf

// 将SM3哈希结果转换为BigNum
void sm3_to_bignum(BigNum* hash, const uint8_t* data, size_t len) {
    uint8_t digest[32];
    sm3(data, len, digest);
    char hash_hex[65];
    for (int i = 0; i < 32; i++) {
        sprintf(hash_hex + i*2, "%02x", digest[i]);
    }
    hash_hex[64] = '\0';
    
    bn_set_hex(hash, hash_hex);
}

//计算ZA,然后计算e=H(ZA||M)
void calculate_challenge_e(BigNum* e, const uint8_t* message, const uint16_t msg_len, const EC_Curve* curve, Point* public_key, const char* sender_id) {
    uint8_t za_data[1024]; // 用于存储ZA计算数据
    size_t za_len = 0;
    
    uint16_t id_len = strlen(sender_id) * 8; // 位长度
    za_data[za_len++] = (id_len >> 8) & 0xFF;
    za_data[za_len++] = id_len & 0xFF;
    memcpy(za_data + za_len, sender_id, strlen(sender_id));
    za_len += strlen(sender_id);
    uint8_t temp[32];
    for (int i = 0; i < 32; i++) {
        za_data[za_len + i] = (curve->a->data[7 - i/4] >> (8 * (3 - i%4))) & 0xFF;
    }
    za_len += 32;
    for (int i = 0; i < 32; i++) {
        za_data[za_len + i] = (curve->b->data[7 - i/4] >> (8 * (3 - i%4))) & 0xFF;
    }
    za_len += 32;
    for (int i = 0; i < 32; i++) {
        za_data[za_len + i] = (curve->G->x->data[7 - i/4] >> (8 * (3 - i%4))) & 0xFF;
    }
    za_len += 32;
    for (int i = 0; i < 32; i++) {
        za_data[za_len + i] = (curve->G->y->data[7 - i/4] >> (8 * (3 - i%4))) & 0xFF;
    }
    za_len += 32;
    for (int i = 0; i < 32; i++) {
        za_data[za_len + i] = (public_key->x->data[7 - i/4] >> (8 * (3 - i%4))) & 0xFF;
    }
    za_len += 32;
    for (int i = 0; i < 32; i++) {
        za_data[za_len + i] = (public_key->y->data[7 - i/4] >> (8 * (3 - i%4))) & 0xFF;
    }
    za_len += 32;
    BigNum* za = bn_create(8);
    sm3_to_bignum(za, za_data, za_len);
    uint8_t* e_data = malloc(32 + msg_len);
    if (!e_data) {
        printf("内存分配失败!\n");
        bn_destroy(za);
        return;
    }
    for (int i = 0; i < 32; i++) {
        e_data[i] = (za->data[7 - i/4] >> (8 * (3 - i%4))) & 0xFF;
    }
    memcpy(e_data + 32, message, msg_len);
    sm3_to_bignum(e, e_data, 32 + msg_len);
    bn_destroy(za);
    free(e_data);
}

// SM2签名函数
// 参数：private_key - 私钥, challenge_e - 消息摘要, r,s - 输出签名值, curve - 椭圆曲线参数
void sm2_sign(const BigNum* private_key, const BigNum* challenge_e, 
              BigNum* r, BigNum* s, const EC_Curve* curve) {
    BigNum* k = bn_create(8);
    generate_sm2_k(k, curve->n);
    Point* kG = create_point();
    EC_point_mul(kG, curve->G, k, curve);
    bn_mod_add(r, kG->x, challenge_e, curve->n);
    BigNum* one_plus_d = bn_create(8);
    BigNum* one = bn_create(8);
    bn_set_one(one);
    bn_mod_add(one_plus_d, one, private_key, curve->n);
    
    BigNum* inv = bn_create(8);
    mod_inverse(inv, one_plus_d, curve->n);
    
    BigNum* r_times_d = bn_create(8);
    bn_mod_mul(r_times_d, r, private_key, curve->n);
    
    BigNum* k_minus_rd = bn_create(8);
    bn_mod_sub(k_minus_rd, k, r_times_d, curve->n);
    
    bn_mod_mul(s, inv, k_minus_rd, curve->n);
    
    bn_destroy(k);
    destroy_point(kG);
    bn_destroy(one);
    bn_destroy(one_plus_d);
    bn_destroy(inv);
    bn_destroy(r_times_d);
    bn_destroy(k_minus_rd);
}

// SM2验签函数
// 参数：public_key - 公钥, challenge_e - 消息摘要, r,s - 签名值, curve - 椭圆曲线参数
// 返回：1表示验签成功，0表示验签失败
int sm2_verify(const Point* public_key, const BigNum* challenge_e,
               const BigNum* r, const BigNum* s, const EC_Curve* curve) {
    // 1. 检查 r, s ∈ [1, n-1]
    BigNum* zero = bn_create(8);
    bn_set_zero(zero);
    
    if (bn_cmp(r, zero) <= 0 || bn_cmp(r, curve->n) >= 0 ||
        bn_cmp(s, zero) <= 0 || bn_cmp(s, curve->n) >= 0) {
        bn_destroy(zero);
        return 0; // 验签失败
    }
    
    BigNum* t = bn_create(8);
    bn_mod_add(t, r, s, curve->n);
    
    if (bn_cmp(t, zero) == 0) {
        bn_destroy(zero);
        bn_destroy(t);
        return 0; // 验签失败
    }
    Point* sG = create_point();
    Point* tPA = create_point();
    Point* result = create_point();
    
    EC_point_mul(sG, curve->G, s, curve);
    EC_point_mul(tPA, public_key, t, curve);
    EC_point_add(result, sG, tPA, curve);
    
    BigNum* R = bn_create(8);
    bn_mod_add(R, result->x, challenge_e, curve->n);
    
    int verify_result = (bn_cmp(R, r) == 0) ? 1 : 0;
    
    bn_destroy(zero);
    bn_destroy(t);
    destroy_point(sG);
    destroy_point(tPA);
    destroy_point(result);
    bn_destroy(R);
    
    return verify_result;
}

// 内存管理函数
msg_convert* create_msg_convert() {
    msg_convert* msg = malloc(sizeof(msg_convert));
    if (msg) {
        msg->message = NULL;
        msg->msg_len = 0;
        msg->sender_id = NULL;
        msg->signature.r = bn_create(8);
        msg->signature.s = bn_create(8);
        msg->public_key = create_point();
    }
    return msg;
}

void destroy_msg_convert(msg_convert* msg) {
    if (msg) {
        if (msg->message) free(msg->message);
        if (msg->sender_id) free(msg->sender_id);
        bn_destroy(msg->signature.r);
        bn_destroy(msg->signature.s);
        destroy_point(msg->public_key);
        free(msg);
    }
}

// 1. 签名者A - 生成签名消息
msg_convert* sm2_sender_A(const uint8_t* message, size_t msg_len, const char* sender_id, 
                         const EC_Curve* curve) {
    printf("\n[签名者 Alice] 正在处理签名请求...\n");
    printf("用户ID: %s\n", sender_id);
    printf("消息内容: %.*s\n", (int)msg_len, message);
    printf("\n");
    
    // A internal private key generation (confidential)
    BigNum* private_key = bn_create(8);
    printf("[Alice] 正在安全生成私钥...\n");
    random_bignum_range(private_key, curve->n);
    printf("[Alice] 私钥已生成（保密存储）\n");
    printf("\n");
    
    // Calculate and prepare public key
    Point* public_key = create_point();
    EC_point_mul(public_key, curve->G, private_key, curve);
    printf("[Alice] 生成公钥:\n");
    printf("  X: ");
    bn_print_hex(public_key->x);
    printf("\n  Y: ");
    bn_print_hex(public_key->y);
    printf("\n");
    
    // Create message structure
    msg_convert* msg_from_A = create_msg_convert();
    if (!msg_from_A) {
        printf("Memory allocation failed!\n");
        return NULL;
    }
    
    // 复制消息
    msg_from_A->message = malloc(msg_len);
    memcpy(msg_from_A->message, message, msg_len);
    msg_from_A->msg_len = msg_len;
    
    // 复制发送者ID
    msg_from_A->sender_id = malloc(strlen(sender_id) + 1);
    strcpy(msg_from_A->sender_id, sender_id);
    
    // 使用内部生成的公钥
    bn_copy(msg_from_A->public_key->x, public_key->x);
    bn_copy(msg_from_A->public_key->y, public_key->y);
    
    // 计算挑战值e = H(ZA || M)
    BigNum* challenge_e = bn_create(8);
    calculate_challenge_e(challenge_e, message, msg_len, curve, msg_from_A->public_key, sender_id);
    
    // Generate digital signature
    printf("\n[Alice] 正在生成数字签名...\n");
    sm2_sign(private_key, challenge_e, msg_from_A->signature.r, msg_from_A->signature.s, curve);
    
    printf("[Alice] 签名生成成功:\n");
    printf("  r = ");
    bn_print_hex(msg_from_A->signature.r);
    printf("\n  s = ");
    bn_print_hex(msg_from_A->signature.s);
    printf("\n");
    printf("\n[Alice] 签名处理完成！\n");
    
    // 清理内部私钥（保密销毁）
    bn_destroy(private_key);
    destroy_point(public_key);
    bn_destroy(challenge_e);
    
    return msg_from_A;
}

// 2. 传输模拟函数
msg_convert* transmission_simulate(msg_convert* message_from_A) {
    printf("=== 传输模拟 ===\n");
    printf("模拟网络传输...\n");
    
    // 提供攻击选项
    printf("传输选项:\n");
    printf("1 - 正常传输（消息不变）\n");
    printf("2 - 模拟攻击（篡改消息）\n");
    printf("请选择 (1 或 2): ");
    
    int choice;
    scanf("%d", &choice);
    
    switch (choice) {
        case 1:
            printf("✓ 选择正常传输，数据完整性保持\n\n");
            break;
            
        case 2:
            printf("模拟攻击者篡改消息\n");
            printf("原始消息: %.*s\n", (int)message_from_A->msg_len, message_from_A->message);
            
            printf("请输入篡改后的消息: ");
            char tampered_message[256];
            getchar(); // 清除换行符
            fgets(tampered_message, sizeof(tampered_message), stdin);
            
            // 移除换行符
            size_t len = strlen(tampered_message);
            if (len > 0 && tampered_message[len-1] == '\n') {
                tampered_message[len-1] = '\0';
                len--;
            }
            
            // 替换消息内容
            free(message_from_A->message);
            message_from_A->message = malloc(len + 1);
            memcpy(message_from_A->message, tampered_message, len + 1);
            message_from_A->msg_len = len;
            
            printf("消息已被篡改为: %s\n", tampered_message);
            printf("注意：签名仍然是原始消息的签名！\n\n");
            break;
            
        default:
            printf("无效选择，默认正常传输\n\n");
            break;
    }
    
    printf("传输完成\n\n");
    return message_from_A;
}

// 3. 验签者B - 验证接收到的签名
int sm2_receiver_B(msg_convert* message_to_B, const EC_Curve* curve) {
    printf("\n[验证者 Bob] 正在验证接收到的签名...\n");
    printf("发送者ID: %s\n", message_to_B->sender_id);
    printf("收到消息: %.*s\n", (int)message_to_B->msg_len, message_to_B->message);
    printf("收到签名:\n");
    printf("  r = ");
    bn_print_hex(message_to_B->signature.r);
    printf("\n  s = ");
    bn_print_hex(message_to_B->signature.s);
    printf("\n");
    
    printf("\n[Bob] 开始验证签名...\n");
    
    // 重新计算挑战值e = H(ZA || M)
    BigNum* challenge_e = bn_create(8);
    calculate_challenge_e(challenge_e, message_to_B->message, message_to_B->msg_len, 
                         curve, message_to_B->public_key, message_to_B->sender_id);
    
    // 验证数字签名
    int verify_result = sm2_verify(message_to_B->public_key, challenge_e, 
                                  message_to_B->signature.r, message_to_B->signature.s, curve);
    
    if (verify_result == 1) {
        printf("[Bob] 验证成功！消息真实可信且未被篡改\n");
    } else {
        printf("[Bob] 验证失败！消息来源不可信或内容已被篡改\n");
    }
    
    // 清理临时变量
    bn_destroy(challenge_e);
    
    return verify_result;
}

// 完整流程测试函数
void test_sm2_process() {
    printf("=== SM2完整数字签名流程测试 ===\n\n");
    
    // 初始化随机数生成器
    random_init();
    
    // 初始化SM2椭圆曲线
    EC_Curve sm2_curve;
    init_EC_curve(&sm2_curve, 
                  SM2_A_HEX,  // a
                  SM2_B_HEX,  // b  
                  SM2_P_HEX,  // p
                  SM2_GX_HEX, // Gx
                  SM2_GY_HEX, // Gy
                  SM2_N_HEX); // n
    
    // 用户输入消息
    char input_message[256];
    const char* sender_id = "ALICE@COMPANY.COM";
    printf("请输入要签名的消息: ");
    fgets(input_message, sizeof(input_message), stdin);
    
    // 移除换行符
    size_t msg_len = strlen(input_message);
    if (msg_len > 0 && input_message[msg_len-1] == '\n') {
        input_message[msg_len-1] = '\0';
        msg_len--;
    }
    
    printf("准备签名的消息: %s\n\n", input_message);
    
    // 1. 签名者A生成签名消息
    msg_convert* message_from_A = sm2_sender_A((const uint8_t*)input_message, 
                                               msg_len, sender_id, 
                                               &sm2_curve);
    
    if (!message_from_A) {
        printf("签名者A处理失败!\n");
        goto cleanup;
    }
    
    // 2. 传输模拟
    msg_convert* message_to_B = transmission_simulate(message_from_A);
    
    // 3. 验签者B验证签名
    int verification_result = sm2_receiver_B(message_to_B, &sm2_curve);
    
    if (verification_result) {
        printf("🎉 SM2数字签名流程测试成功!\n");
    } else {
        printf("❌ SM2数字签名流程测试失败!\n");
    }

cleanup:
    // 清理内存
    destroy_EC_curve(&sm2_curve);
    if (message_from_A) destroy_msg_convert(message_from_A);
    
    printf("=== 测试结束 ===\n\n");
}
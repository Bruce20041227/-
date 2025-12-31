#include "ot.h"
#include <stdio.h>
#include <string.h>

// 外部声明SM3函数
extern void sm3(const uint8_t *data, size_t len, uint8_t digest[32]);

// 外部声明SM4函数
extern void sm4_gen_key(const uint32_t key[4], uint32_t rk[32]);
extern void sm4_encrypt_decrypt(const uint8_t input[16], uint8_t output[16], const uint32_t rk[32]);

// 初始化发送方
OT_Sender* ot_sender_init(uint8_t* m0, uint8_t* m1, size_t msg_len) {
    OT_Sender* sender = (OT_Sender*)malloc(sizeof(OT_Sender));
    if (!sender) return NULL;
    
    sender->curve = (EC_Curve*)malloc(sizeof(EC_Curve));
    init_EC_curve(sender->curve, SM2_A_HEX, SM2_B_HEX, SM2_P_HEX, 
                  SM2_GX_HEX, SM2_GY_HEX, SM2_N_HEX);
    
    sender->a = bn_create(8);
    sender->A = create_point();
    
    sender->msg_len = msg_len;
    sender->m0 = (uint8_t*)malloc(msg_len);
    sender->m1 = (uint8_t*)malloc(msg_len);
    memcpy(sender->m0, m0, msg_len);
    memcpy(sender->m1, m1, msg_len);
    
    return sender;
}

// 初始化接收方
OT_Receiver* ot_receiver_init(int choice) {
    OT_Receiver* receiver = (OT_Receiver*)malloc(sizeof(OT_Receiver));
    if (!receiver) return NULL;
    receiver->curve = (EC_Curve*)malloc(sizeof(EC_Curve));
    init_EC_curve(receiver->curve, SM2_A_HEX, SM2_B_HEX, SM2_P_HEX, 
                  SM2_GX_HEX, SM2_GY_HEX, SM2_N_HEX);
    
    receiver->choice = choice;
    receiver->b = bn_create(8);
    receiver->B = create_point();
    receiver->received_msg = NULL;
    receiver->msg_len = 0;
    
    return receiver;
}

// 发送方生成密钥对
void ot_sender_generate_keys(OT_Sender* sender) {
    random_bignum_range(sender->a, sender->curve->n);
    
    EC_point_mul(sender->A, sender->curve->G, sender->a, sender->curve);
    
    printf("[发送方] 生成密钥对完成\n");
    printf("[发送方] 公钥 A.x = ");
    bn_print_hex(sender->A->x);
    printf("\n");
}

// 接收方生成密钥对
void ot_receiver_generate_keys(OT_Receiver* receiver, Point* sender_A) {
    
    random_bignum_range(receiver->b, receiver->curve->n);
    
    Point* bG = create_point();
    EC_point_mul(bG, receiver->curve->G, receiver->b, receiver->curve);
    
    if (receiver->choice == 0) {
        // B = b*G
        copy_point(receiver->B, bG);
    } else {
        // B = b*G + A
        EC_point_add(receiver->B, bG, sender_A, receiver->curve);
    }
    
    destroy_point(bG);
    
    printf("[接收方] 选择: %d\n", receiver->choice);
    printf("[接收方] 生成密钥对完成\n");
    printf("[接收方] 公钥 B.x = ");
    bn_print_hex(receiver->B->x);
    printf("\n");
}

// 使用SM3从椭圆曲线点派生密钥
void point_to_key_material(Point* point, uint8_t key_material[32]) {
    uint8_t point_bytes[64];
    for (int i = 0; i < 32; i++) {
        point_bytes[i] = (point->x->data[7 - i/4] >> (8 * (3 - i%4))) & 0xFF;
    }
    for (int i = 0; i < 32; i++) {
        point_bytes[32 + i] = (point->y->data[7 - i/4] >> (8 * (3 - i%4))) & 0xFF;
    }
    
    sm3(point_bytes, 64, key_material);
}

// 发送方加密两个消息
void ot_sender_encrypt_messages(OT_Sender* sender, Point* receiver_B, 
                                 uint8_t* encrypted_m0, uint8_t* encrypted_m1) {
    
    Point* K0 = create_point();
    EC_point_mul(K0, receiver_B, sender->a, sender->curve);
    
    Point* K1 = create_point();
    Point* neg_A = create_point();
    copy_point(neg_A, sender->A);
    bn_sub(neg_A->y, sender->curve->p, sender->A->y);
    
    Point* B_minus_A = create_point();
    EC_point_add(B_minus_A, receiver_B, neg_A, sender->curve);
    EC_point_mul(K1, B_minus_A, sender->a, sender->curve);
    
    printf("[发送方] 计算共享密钥完成\n");
    
    uint8_t key0[32];
    uint8_t key1[32];
    point_to_key_material(K0, key0);
    point_to_key_material(K1, key1);
    
    uint32_t sm4_key0[4], sm4_key1[4];
    for (int i = 0; i < 4; i++) {
        sm4_key0[i] = (key0[i*4] << 24) | (key0[i*4+1] << 16) | 
                      (key0[i*4+2] << 8) | key0[i*4+3];
        sm4_key1[i] = (key1[i*4] << 24) | (key1[i*4+1] << 16) | 
                      (key1[i*4+2] << 8) | key1[i*4+3];
    }
    
    uint32_t rk0[32], rk1[32];
    sm4_gen_key(sm4_key0, rk0);
    sm4_gen_key(sm4_key1, rk1);
    
    size_t encrypted_len = ((sender->msg_len + 15) / 16) * 16;
    size_t blocks = (sender->msg_len + 15) / 16;
    
    for (size_t i = 0; i < blocks; i++) {
        uint8_t input[16] = {0};
        size_t block_size = (i == blocks - 1) ? (sender->msg_len - i * 16) : 16;
        memcpy(input, sender->m0 + i * 16, block_size);
        sm4_encrypt_decrypt(input, encrypted_m0 + i * 16, rk0);
        
        memset(input, 0, 16);
        memcpy(input, sender->m1 + i * 16, block_size);
        sm4_encrypt_decrypt(input, encrypted_m1 + i * 16, rk1);
    }
    
    printf("[发送方] 消息加密完成\n");
    printf("[发送方] 加密后的消息0 (前16字节): ");
    for (int i = 0; i < 16 && i < encrypted_len; i++) {
        printf("%02x", encrypted_m0[i]);
    }
    printf("\n");
    printf("[发送方] 加密后的消息1 (前16字节): ");
    for (int i = 0; i < 16 && i < encrypted_len; i++) {
        printf("%02x", encrypted_m1[i]);
    }
    printf("\n");
    destroy_point(K0);
    destroy_point(K1);
    destroy_point(neg_A);
    destroy_point(B_minus_A);
}

// 接收方解密选择的消息
void ot_receiver_decrypt_message(OT_Receiver* receiver, Point* sender_A,
                                  uint8_t* encrypted_m0, uint8_t* encrypted_m1) {
    Point* K = create_point();
    EC_point_mul(K, sender_A, receiver->b, receiver->curve);
    
    printf("[接收方] 计算共享密钥完成\n");
    uint8_t key[32];
    point_to_key_material(K, key);
    uint32_t sm4_key[4];
    for (int i = 0; i < 4; i++) {
        sm4_key[i] = (key[i*4] << 24) | (key[i*4+1] << 16) | 
                     (key[i*4+2] << 8) | key[i*4+3];
    }
    
    uint32_t rk[32], rk_dec[32];
    sm4_gen_key(sm4_key, rk);
    for (int i = 0; i < 32; i++) {
        rk_dec[i] = rk[31 - i];
    }
    
    uint8_t* encrypted_msg = (receiver->choice == 0) ? encrypted_m0 : encrypted_m1;
    
    size_t msg_len = 64;
    receiver->msg_len = msg_len;
    receiver->received_msg = (uint8_t*)malloc(msg_len);
    
    size_t blocks = (msg_len + 15) / 16;
    for (size_t i = 0; i < blocks; i++) {
        uint8_t output[16];
        sm4_encrypt_decrypt(encrypted_msg + i * 16, output, rk_dec);
        
        size_t block_size = (i == blocks - 1) ? (msg_len - i * 16) : 16;
        memcpy(receiver->received_msg + i * 16, output, block_size);
    }
    
    printf("[接收方] 消息解密完成\n");
    printf("[接收方] 解密后的消息: %s\n", receiver->received_msg);
    destroy_point(K);
}

void ot_sender_destroy(OT_Sender* sender) {
    if (sender) {
        if (sender->a) bn_destroy(sender->a);
        if (sender->A) destroy_point(sender->A);
        if (sender->m0) free(sender->m0);
        if (sender->m1) free(sender->m1);
        if (sender->curve) {
            destroy_EC_curve(sender->curve);
            free(sender->curve);
        }
        free(sender);
    }
}

void ot_receiver_destroy(OT_Receiver* receiver) {
    if (receiver) {
        if (receiver->b) bn_destroy(receiver->b);
        if (receiver->B) destroy_point(receiver->B);
        if (receiver->received_msg) free(receiver->received_msg);
        if (receiver->curve) {
            destroy_EC_curve(receiver->curve);
            free(receiver->curve);
        }
        free(receiver);
    }
}

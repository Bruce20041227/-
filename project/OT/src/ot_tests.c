#include "ot.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#endif

// 简单的点序列化/反序列化
void point_to_bytes(const Point* point, uint8_t* buffer) {
    for (int i = 0; i < 32; i++) {
        buffer[i] = (point->x->data[7 - i/4] >> (8 * (3 - i%4))) & 0xFF;
        buffer[32 + i] = (point->y->data[7 - i/4] >> (8 * (3 - i%4))) & 0xFF;
    }
}

Point* bytes_to_point(const uint8_t* buffer) {
    Point* point = create_point();
    char hex[65];
    for (int i = 0; i < 32; i++) {
        sprintf(hex + i*2, "%02x", buffer[i]);
    }
    hex[64] = '\0';
    bn_set_hex(point->x, hex);
    
    for (int i = 0; i < 32; i++) {
        sprintf(hex + i*2, "%02x", buffer[32 + i]);
    }
    hex[64] = '\0';
    bn_set_hex(point->y, hex);
    return point;
}

// OT协议测试函数（带模拟传输）
void test_ot_protocol(int choice) {
    uint8_t m0[64] = "m0: Fu Chengyang : 2024302182027";
    uint8_t m1[64] = "m1: Fu Chengyang : 2024302182027";
    
    printf("\n原始消息 0: %s\n", m0);
    printf("原始消息 1: %s\n", m1);
    printf("接收方选择: %d (想要获取消息%d)\n\n", choice, choice);
    
    // ===== 步骤1: 初始化 =====
    printf("===== 步骤1: 初始化 =====\n");
    OT_Sender* sender = ot_sender_init(m0, m1, 64);
    OT_Receiver* receiver = ot_receiver_init(choice);
    printf("发送方和接收方初始化完成\n\n");
    
    // ===== 步骤2: 发送方生成密钥对并传输公钥A =====
    printf("===== 步骤2: 发送方生成密钥对 =====\n");
    ot_sender_generate_keys(sender);
    
    uint8_t buffer_A[64];
    point_to_bytes(sender->A, buffer_A);
    printf("[传输 发送方->接收方] 公钥A (64字节)\n");
    Point* received_A = bytes_to_point(buffer_A);
    printf("\n");
    
    // ===== 步骤3: 接收方生成密钥对并传输公钥B =====
    printf("===== 步骤3: 接收方生成密钥对 =====\n");
    ot_receiver_generate_keys(receiver, received_A);
    
    uint8_t buffer_B[64];
    point_to_bytes(receiver->B, buffer_B);
    printf("[传输 接收方->发送方] 公钥B (64字节)\n");
    Point* received_B = bytes_to_point(buffer_B);
    printf("\n");
    
    // ===== 步骤4: 发送方加密并传输消息 =====
    printf("===== 步骤4: 发送方加密两个消息 =====\n");
    size_t encrypted_len = ((64 + 15) / 16) * 16;
    uint8_t* encrypted_m0 = (uint8_t*)malloc(encrypted_len);
    uint8_t* encrypted_m1 = (uint8_t*)malloc(encrypted_len);
    
    ot_sender_encrypt_messages(sender, received_B, encrypted_m0, encrypted_m1);
    
    uint8_t* received_enc_m0 = (uint8_t*)malloc(encrypted_len);
    uint8_t* received_enc_m1 = (uint8_t*)malloc(encrypted_len);
    memcpy(received_enc_m0, encrypted_m0, encrypted_len);
    memcpy(received_enc_m1, encrypted_m1, encrypted_len);
    printf("[传输 发送方->接收方] 加密消息(E0, E1) (%zu字节)\n", encrypted_len * 2);
    printf("\n");
    
    // ===== 步骤5: 接收方解密 =====
    printf("===== 步骤5: 接收方解密选择的消息 =====\n");
    ot_receiver_decrypt_message(receiver, received_A, received_enc_m0, received_enc_m1);
    printf("\n");
    
    // ===== 验证结果 =====
    printf("===== 验证结果 =====\n");
    uint8_t* expected_msg = (choice == 0) ? m0 : m1;
    if (memcmp(receiver->received_msg, expected_msg, 64) == 0) {
        printf("✓ 接收方成功获取消息%d!\n", choice);
    } else {
        printf("✗ 接收方解密失败!\n");
    }
    
    free(encrypted_m0);
    free(encrypted_m1);
    free(received_enc_m0);
    free(received_enc_m1);
    destroy_point(received_A);
    destroy_point(received_B);
    ot_sender_destroy(sender);
    ot_receiver_destroy(receiver);
}

// 运行所有测试
void run_all_ot_tests() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    
    random_init();
    
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════════╗\n");
    printf("║  基于SM2和SM4的1-out-of-2不经意传输协议 (OT Protocol)        ║\n");
    printf("╚═══════════════════════════════════════════════════════════════╝\n");
    
    printf("\n========== 测试1: 接收方选择消息0 ==========\n");
    test_ot_protocol(0);
    
    printf("\n\n========== 测试2: 接收方选择消息1 ==========\n");
    test_ot_protocol(1);
    
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════════╗\n");
    printf("║  所有OT协议测试完成!                                          ║\n");
    printf("╚═══════════════════════════════════════════════════════════════╝\n");
}

// 从文件读取消息
int read_message_from_file(const char* filename, uint8_t* buffer, size_t max_len) {
    FILE* f = fopen(filename, "rb");
    if (!f) {
        // 不打印错误信息，让调用者处理
        return -1;
    }
    
    size_t len = fread(buffer, 1, max_len - 1, f);
    buffer[len] = '\0';
    fclose(f);
    
    if (len < max_len) {
        memset(buffer + len, 0, max_len - len);
    }
    
    return len;
}

// 将数据写入文件
void write_data_to_file(const char* filename, const uint8_t* buffer, size_t len) {
#ifdef _WIN32
    // 创建目录（如果不存在）
    char dir[256];
    strcpy(dir, filename);
    char* last_slash = strrchr(dir, '/');
    if (last_slash == NULL) {
        last_slash = strrchr(dir, '\\');
    }
    if (last_slash != NULL) {
        *last_slash = '\0';
        CreateDirectoryA(dir, NULL);
    }
#endif
    
    FILE* f = fopen(filename, "wb");
    if (!f) {
        printf("[错误] 无法创建文件 %s\n", filename);
        return;
    }
    fwrite(buffer, 1, len, f);
    fclose(f);
}

// 从文件读取数据
int read_data_from_file(const char* filename, uint8_t* buffer, size_t len) {
    FILE* f = fopen(filename, "rb");
    if (!f) {
        printf("[错误] 无法读取文件 %s\n", filename);
        return -1;
    }
    size_t read_len = fread(buffer, 1, len, f);
    fclose(f);
    return read_len;
}

// 实际的OT协议运行函数
void run_ot_protocol() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    // 创建必要的目录
    CreateDirectoryA("sender", NULL);
    CreateDirectoryA("receiver", NULL);
#endif
    
    random_init();
    
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════════╗\n");
    printf("║  基于SM2和SM4的1-out-of-2不经意传输协议                      ║\n");
    printf("╚═══════════════════════════════════════════════════════════════╝\n");
    printf("\n");
    
    // ==================== 发送方 (Sender) ====================
    printf("==================== 发送方操作 ====================\n\n");
    
    // 步骤1: 读取发送方的两个消息
    printf("===== 步骤1: 发送方读取消息文件 =====\n");
    uint8_t m0[64] = {0};
    uint8_t m1[64] = {0};
    
    // 尝试多个可能的路径
    if (read_message_from_file("docs/m0.txt", m0, 64) < 0) {
        if (read_message_from_file("sender/message0.txt", m0, 64) < 0) {
            if (read_message_from_file("../docs/m0.txt", m0, 64) < 0) {
                printf("使用默认消息0\n");
                strcpy((char*)m0, "Default message 0");
            }
        }
    }
    printf("[发送方持有] 消息0: %s\n", m0);
    
    if (read_message_from_file("docs/m1.txt", m1, 64) < 0) {
        if (read_message_from_file("sender/message1.txt", m1, 64) < 0) {
            if (read_message_from_file("../docs/m1.txt", m1, 64) < 0) {
                printf("使用默认消息1\n");
                strcpy((char*)m1, "Default message 1");
            }
        }
    }
    printf("[发送方持有] 消息1: %s\n\n", m1);
    
    // 步骤2: 发送方初始化
    printf("===== 步骤2: 发送方初始化协议 =====\n");
    OT_Sender* sender = ot_sender_init(m0, m1, 64);
    printf("[发送方] 协议初始化完成\n\n");
    
    // 步骤3: 发送方生成密钥对
    printf("===== 步骤3: 发送方生成密钥对 =====\n");
    ot_sender_generate_keys(sender);
    printf("[发送方持有] 私钥a和公钥A\n");
    
    // 将公钥A写入文件（模拟传输）
    uint8_t buffer_A[64];
    point_to_bytes(sender->A, buffer_A);
    write_data_to_file("sender/pubkey_A.dat", buffer_A, 64);
    printf("[传输] sender/pubkey_A.dat -> receiver/pubkey_A.dat (64字节)\n");
    printf("        发送方将公钥A发送给接收方\n\n");
    
    // ==================== 接收方 (Receiver) ====================
    printf("==================== 接收方操作 ====================\n\n");
    
    // 步骤4: 接收方输入选择
    printf("===== 步骤4: 接收方输入选择 =====\n");
    int choice;
    printf("请输入您的选择 (0 或 1): ");
    scanf("%d", &choice);
    
    if (choice != 0 && choice != 1) {
        printf("无效选择，默认为0\n");
        choice = 0;
    }
    printf("[接收方持有] 选择位: %d\n\n", choice);
    
    // 步骤5: 接收方初始化
    printf("===== 步骤5: 接收方初始化协议 =====\n");
    OT_Receiver* receiver = ot_receiver_init(choice);
    printf("[接收方] 协议初始化完成\n\n");
    
    // 步骤6: 接收方接收公钥A
    printf("===== 步骤6: 接收方接收公钥A =====\n");
    uint8_t recv_buffer_A[64];
    if (read_data_from_file("sender/pubkey_A.dat", recv_buffer_A, 64) < 0) {
        printf("[错误] 无法接收公钥A\n");
        return;
    }
    Point* received_A = bytes_to_point(recv_buffer_A);
    printf("[接收方持有] 公钥A\n\n");
    
    // 步骤7: 接收方生成密钥对
    printf("===== 步骤7: 接收方生成密钥对 =====\n");
    ot_receiver_generate_keys(receiver, received_A);
    printf("[接收方持有] 私钥b和公钥B (B隐藏了选择信息)\n");
    
    // 将公钥B写入文件（模拟传输）
    uint8_t buffer_B[64];
    point_to_bytes(receiver->B, buffer_B);
    write_data_to_file("receiver/pubkey_B.dat", buffer_B, 64);
    printf("[传输] receiver/pubkey_B.dat -> sender/pubkey_B.dat (64字节)\n");
    printf("        接收方将公钥B发送给发送方\n\n");
    
    // ==================== 发送方继续 ====================
    printf("==================== 发送方继续操作 ====================\n\n");
    
    // 步骤8: 发送方接收公钥B
    printf("===== 步骤8: 发送方接收公钥B =====\n");
    uint8_t recv_buffer_B[64];
    if (read_data_from_file("receiver/pubkey_B.dat", recv_buffer_B, 64) < 0) {
        printf("[错误] 无法接收公钥B\n");
        return;
    }
    Point* received_B = bytes_to_point(recv_buffer_B);
    printf("[发送方持有] 公钥B\n\n");
    
    // 步骤9: 发送方加密消息
    printf("===== 步骤9: 发送方加密两个消息 =====\n");
    size_t encrypted_len = ((64 + 15) / 16) * 16;
    uint8_t* encrypted_m0 = (uint8_t*)malloc(encrypted_len);
    uint8_t* encrypted_m1 = (uint8_t*)malloc(encrypted_len);
    
    ot_sender_encrypt_messages(sender, received_B, encrypted_m0, encrypted_m1);
    printf("[发送方持有] 加密消息E0和E1\n");
    
    // 将加密消息写入文件（模拟传输）
    uint8_t* encrypted_buffer = (uint8_t*)malloc(encrypted_len * 2);
    memcpy(encrypted_buffer, encrypted_m0, encrypted_len);
    memcpy(encrypted_buffer + encrypted_len, encrypted_m1, encrypted_len);
    write_data_to_file("sender/encrypted_messages.dat", encrypted_buffer, encrypted_len * 2);
    printf("[传输] sender/encrypted_messages.dat -> receiver/encrypted_messages.dat (%zu字节)\n", encrypted_len * 2);
    printf("        发送方将(E0, E1)发送给接收方\n\n");
    
    // ==================== 接收方继续 ====================
    printf("==================== 接收方继续操作 ====================\n\n");
    
    // 步骤10: 接收方接收加密消息
    printf("===== 步骤10: 接收方接收加密消息 =====\n");
    uint8_t* recv_encrypted_buffer = (uint8_t*)malloc(encrypted_len * 2);
    if (read_data_from_file("sender/encrypted_messages.dat", recv_encrypted_buffer, encrypted_len * 2) < 0) {
        printf("[错误] 无法接收加密消息\n");
        return;
    }
    
    uint8_t* received_enc_m0 = (uint8_t*)malloc(encrypted_len);
    uint8_t* received_enc_m1 = (uint8_t*)malloc(encrypted_len);
    memcpy(received_enc_m0, recv_encrypted_buffer, encrypted_len);
    memcpy(received_enc_m1, recv_encrypted_buffer + encrypted_len, encrypted_len);
    printf("[接收方持有] 加密消息E0和E1\n\n");
    
    // 步骤11: 接收方解密
    printf("===== 步骤11: 接收方解密选择的消息 =====\n");
    ot_receiver_decrypt_message(receiver, received_A, received_enc_m0, received_enc_m1);
    printf("[接收方持有] 解密后的消息%d\n\n", choice);
    
    // 步骤12: 保存结果
    printf("===== 步骤12: 保存结果 =====\n");
    write_data_to_file("receiver/received_message.txt", receiver->received_msg, 64);
    printf("[接收方] 消息已保存到 receiver/received_message.txt\n");
    printf("接收到的消息: %s\n\n", receiver->received_msg);
    
    // 验证
    uint8_t* expected_msg = (choice == 0) ? m0 : m1;
    if (memcmp(receiver->received_msg, expected_msg, 64) == 0) {
        printf("✓ 验证成功! 接收方正确获取了消息%d\n\n", choice);
    } else {
        printf("✗ 验证失败!\n\n");
    }
    
    printf("==================== 协议执行完成 ====================\n");
    printf("文件分布:\n");
    printf("  sender/ - 发送方持有: message0.txt, message1.txt, pubkey_A.dat, encrypted_messages.dat\n");
    printf("  receiver/ - 接收方持有: pubkey_B.dat, received_message.txt\n");
    printf("\n协议特性:\n");
    printf("  ✓ 接收方隐私: 发送方不知道接收方选择了哪个消息\n");
    printf("  ✓ 发送方安全: 接收方只能获得一个消息\n");
    printf("  ✓ 所有数据通过文件交换传输\n");
    
    // 清理资源
    free(encrypted_m0);
    free(encrypted_m1);
    free(encrypted_buffer);
    free(recv_encrypted_buffer);
    free(received_enc_m0);
    free(received_enc_m1);
    destroy_point(received_A);
    destroy_point(received_B);
    ot_sender_destroy(sender);
    ot_receiver_destroy(receiver);
}

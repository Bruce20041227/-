#include "sm2_file.h"
#include "sm2.h"
#include "random.h"
#include "EC.h"
#include <stdio.h>
#include <stdlib.h>

// 文件操作测试函数
void test_sm2_file_operations() {
    printf("==========================================\n");
    printf("     SM2 文件签名与验签测试\n");
    printf("==========================================\n");
    printf("\n");
    
    // 初始化随机数生成器
    printf("[系统] 初始化随机数生成器...\n");
    random_init();
    printf("[系统] 随机数生成器初始化完成\n");
    printf("\n");
    
    // 初始化SM2椭圆曲线
    printf("[系统] 初始化SM2椭圆曲线参数...\n");
    EC_Curve sm2_curve;
    init_EC_curve(&sm2_curve, 
                  SM2_A_HEX, SM2_B_HEX, SM2_P_HEX, 
                  SM2_GX_HEX, SM2_GY_HEX, SM2_N_HEX);
    printf("[系统] SM2椭圆曲线初始化完成\n");
    printf("\n");
    
    printf("==========================================\n");
    printf("         阶段 1: 签名流程\n");
    printf("==========================================\n");
    printf("\n");
    
    // 1. 从文件读取待签名消息
    printf("[系统] 正在读取待签名文件: %s\n", DOC_TO_SIGN);
    uint8_t* message_to_sign = NULL;
    size_t msg_len = 0;
    
    if (!read_message_from_file(DOC_TO_SIGN, &message_to_sign, &msg_len)) {
        printf("[系统] 签名流程失败: 无法读取待签名文件\n");
        goto cleanup;
    }
    
    printf("[系统] 文件读取成功 (%zu 字节)\n", msg_len);
    printf("[系统] 文件内容: %.*s\n", (int)msg_len, message_to_sign);
    printf("\n");
    
    // 2. 生成签名
    const char* sender_id = "ALICE@COMPANY.COM";
    msg_convert* signed_msg = sm2_sender_A(message_to_sign, msg_len, sender_id, &sm2_curve);
    
    if (!signed_msg) {
        printf("[系统] 签名生成失败!\n");
        free(message_to_sign);
        goto cleanup;
    }
    
    // 3. 将签名写入文件sig1
    printf("\n[系统] 正在保存签名到文件: %s\n", SIG_FILE_1);
    if (!write_signature_to_file(SIG_FILE_1, signed_msg)) {
        printf("[系统] 签名写入失败!\n");
        free(message_to_sign);
        destroy_msg_convert(signed_msg);
        goto cleanup;
    }
    printf("[系统] 签名已成功保存\n");
    printf("\n");
    
    printf("==========================================\n");
    printf("         阶段 2: 验签流程\n");
    printf("==========================================\n");
    printf("\n");
    
    // 4. 从文件读取待验证消息
    printf("[系统] 正在读取待验证文件: %s\n", DOC_TO_VER);
    uint8_t* message_to_verify = NULL;
    size_t verify_msg_len = 0;
    
    if (!read_message_from_file(DOC_TO_VER, &message_to_verify, &verify_msg_len)) {
        printf("[系统] 验签流程失败: 无法读取待验证文件\n");
        free(message_to_sign);
        destroy_msg_convert(signed_msg);
        goto cleanup;
    }
    
    printf("[系统] 文件读取成功 (%zu 字节)\n", verify_msg_len);
    printf("[系统] 文件内容: %.*s\n", (int)verify_msg_len, message_to_verify);
    printf("\n");
    
    // 5. 让用户选择签名文件
    printf("请选择要使用的签名文件:\n");
    printf("  1 - 使用 %s (刚生成的签名，应该验证成功)\n", SIG_FILE_1);
    printf("  2 - 使用 %s (预设的签名，可能验证失败)\n", SIG_FILE_2);
    printf("请输入选择 (1 或 2): ");
    
    int choice = 0;
    if (scanf("%d", &choice) != 1) {
        printf("[系统] 输入无效，默认使用 %s\n", SIG_FILE_2);
        choice = 2;
        // 清空输入缓冲区
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
    }
    printf("\n");
    
    const char* selected_sig_file;
    if (choice == 1) {
        selected_sig_file = SIG_FILE_1;
        printf("[系统] 已选择: %s\n", selected_sig_file);
    } else {
        selected_sig_file = SIG_FILE_2;
        printf("[系统] 已选择: %s\n", selected_sig_file);
    }
    
    printf("[系统] 正在读取签名文件: %s\n", selected_sig_file);
    msg_convert* verify_msg = create_msg_convert();
    if (!read_signature_from_file(selected_sig_file, verify_msg)) {
        printf("[系统] 验签流程失败: 无法读取签名文件\n");
        free(message_to_sign);
        free(message_to_verify);
        destroy_msg_convert(signed_msg);
        destroy_msg_convert(verify_msg);
        goto cleanup;
    }
    printf("[系统] 签名文件读取成功\n");
    printf("\n");
    
    // 将读取的消息填入结构体
    verify_msg->message = message_to_verify;
    verify_msg->msg_len = verify_msg_len;
    
    // 6. 执行验签
    int verify_result = sm2_receiver_B(verify_msg, &sm2_curve);
    
    if (verify_result) {
        printf("测试结果: 成功\n");
    } else {
        printf("测试结果: 验签失败\n");
    }
    
    // 清理
    free(message_to_sign);
    destroy_msg_convert(signed_msg);
    destroy_msg_convert(verify_msg);
    
cleanup:
    destroy_EC_curve(&sm2_curve);
    printf("\n");
    printf("==========================================\n");
    printf("            测试完成\n");
    printf("==========================================\n");
}

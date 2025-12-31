#include "sm2_file.h"
#include "sm2.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

// 宏定义，用于使用sm2模块的日志函数
#define printf sm2_log_printf

// 从文件读取消息
int read_message_from_file(const char* filename, uint8_t** message, size_t* msg_len) {
    char filepath[512];
    
    // 检查是否是绝对路径（包含盘符或以\开头）
    if ((strlen(filename) > 1 && filename[1] == ':') || filename[0] == '\\' || filename[0] == '/') {
        // 绝对路径，直接使用
        strncpy(filepath, filename, sizeof(filepath) - 1);
        filepath[sizeof(filepath) - 1] = '\0';
    } else {
        // 相对路径，尝试多个可能的位置
        char cwd[256];
        GetCurrentDirectoryA(sizeof(cwd), cwd);
        
        // 尝试1: 当前目录下的docs文件夹
        snprintf(filepath, sizeof(filepath), "%s\\docs\\%s", cwd, filename);
        FILE* test_fp = fopen(filepath, "rb");
        if (!test_fp) {
            // 尝试2: 上级目录的docs文件夹（适用于从output目录运行）
            snprintf(filepath, sizeof(filepath), "%s\\..\\docs\\%s", cwd, filename);
            test_fp = fopen(filepath, "rb");
            if (!test_fp) {
                // 尝试3: 直接使用文件名（可能在当前目录）
                snprintf(filepath, sizeof(filepath), "%s\\%s", cwd, filename);
            } else {
                fclose(test_fp);
            }
        } else {
            fclose(test_fp);
        }
    }
    
    FILE* fp = fopen(filepath, "rb");
    if (!fp) {
        printf("ERROR: Cannot open file %s\n", filepath);
        return 0;
    }
    
    // 获取文件大小
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    
    if (file_size <= 0) {
        printf("ERROR: File %s is empty\n", filename);
        fclose(fp);
        return 0;
    }
    
    // 分配内存并读取
    *message = (uint8_t*)malloc(file_size + 1);
    if (!*message) {
        printf("ERROR: Memory allocation failed\n");
        fclose(fp);
        return 0;
    }
    
    size_t read_size = fread(*message, 1, file_size, fp);
    (*message)[read_size] = '\0';
    *msg_len = read_size;
    
    fclose(fp);
    // 移除这里的输出，统一在调用处输出
    return 1;
}

// 将BigNum转换为32字节数组
void bignum_to_bytes(const BigNum* bn, uint8_t* bytes) {
    memset(bytes, 0, 32);
    for (int i = 0; i < 32; i++) {
        bytes[31 - i] = (bn->data[i/4] >> (8 * (i%4))) & 0xFF;
    }
}

// 将32字节数组转换为BigNum
void bytes_to_bignum(BigNum* bn, const uint8_t* bytes) {
    char hex_str[65];
    for (int i = 0; i < 32; i++) {
        sprintf(hex_str + i*2, "%02x", bytes[i]);
    }
    hex_str[64] = '\0';
    bn_set_hex(bn, hex_str);
}

// 将签名写入文件
int write_signature_to_file(const char* filename, const msg_convert* msg) {
    char filepath[512];
    
    // 检查是否是绝对路径（包含盘符或以\\开头）
    if ((strlen(filename) > 1 && filename[1] == ':') || filename[0] == '\\' || filename[0] == '/') {
        // 绝对路径，直接使用
        strncpy(filepath, filename, sizeof(filepath) - 1);
        filepath[sizeof(filepath) - 1] = '\0';
    } else {
        // 相对路径，尝试多个可能的位置
        char cwd[256];
        GetCurrentDirectoryA(sizeof(cwd), cwd);
        
        // 尝试1: 当前目录下的docs文件夹
        snprintf(filepath, sizeof(filepath), "%s\\docs\\%s", cwd, filename);
        FILE* test_fp = fopen(filepath, "rb");
        if (!test_fp) {
            // 尝试2: 上级目录的docs文件夹（适用于从output目录运行）
            snprintf(filepath, sizeof(filepath), "%s\\..\\docs\\%s", cwd, filename);
            test_fp = fopen(filepath, "rb");
            if (test_fp) {
                fclose(test_fp);
            } else {
                // 如果上级目录的docs也不存在，使用当前目录
                snprintf(filepath, sizeof(filepath), "%s\\%s", cwd, filename);
            }
        } else {
            fclose(test_fp);
        }
    }
    
    FILE* fp = fopen(filepath, "wb");
    if (!fp) {
        printf("ERROR: Cannot create file %s\n", filepath);
        return 0;
    }
    
    SignatureFile sig_file;
    memset(&sig_file, 0, sizeof(SignatureFile));
    
    // 复制发送者ID
    strncpy(sig_file.sender_id, msg->sender_id, sizeof(sig_file.sender_id) - 1);
    
    // 转换公钥
    bignum_to_bytes(msg->public_key->x, sig_file.public_key_x);
    bignum_to_bytes(msg->public_key->y, sig_file.public_key_y);
    
    // 转换签名
    bignum_to_bytes(msg->signature.r, sig_file.sig_r);
    bignum_to_bytes(msg->signature.s, sig_file.sig_s);
    
    // 写入文件
    size_t written = fwrite(&sig_file, sizeof(SignatureFile), 1, fp);
    fclose(fp);
    
    if (written != 1) {
        printf("ERROR: Failed to write signature file\n");
        return 0;
    }
    
    // 移除详细输出，在调用处统一处理
    return 1;
}

// 从文件读取签名
int read_signature_from_file(const char* filename, msg_convert* msg) {
    char filepath[512];
    
    // 检查是否是绝对路径（包含盘符或以\\开头）
    if ((strlen(filename) > 1 && filename[1] == ':') || filename[0] == '\\' || filename[0] == '/') {
        // 绝对路径，直接使用
        strncpy(filepath, filename, sizeof(filepath) - 1);
        filepath[sizeof(filepath) - 1] = '\0';
    } else {
        // 相对路径，尝试多个可能的位置
        char cwd[256];
        GetCurrentDirectoryA(sizeof(cwd), cwd);
        
        // 尝试1: 当前目录下的docs文件夹
        snprintf(filepath, sizeof(filepath), "%s\\docs\\%s", cwd, filename);
        FILE* test_fp = fopen(filepath, "rb");
        if (!test_fp) {
            // 尝试2: 上级目录的docs文件夹（适用于从output目录运行）
            snprintf(filepath, sizeof(filepath), "%s\\..\\docs\\%s", cwd, filename);
            test_fp = fopen(filepath, "rb");
            if (!test_fp) {
                // 尝试3: 直接使用文件名（可能在当前目录）
                snprintf(filepath, sizeof(filepath), "%s\\%s", cwd, filename);
            } else {
                fclose(test_fp);
            }
        } else {
            fclose(test_fp);
        }
    }
    
    FILE* fp = fopen(filepath, "rb");
    if (!fp) {
        printf("ERROR: Cannot open signature file %s\n", filepath);
        return 0;
    }
    
    SignatureFile sig_file;
    size_t read_size = fread(&sig_file, sizeof(SignatureFile), 1, fp);
    fclose(fp);
    
    if (read_size != 1) {
        printf("ERROR: Failed to read signature file\n");
        return 0;
    }
    
    // 复制发送者ID
    msg->sender_id = (char*)malloc(strlen(sig_file.sender_id) + 1);
    strcpy(msg->sender_id, sig_file.sender_id);
    
    // 转换公钥
    bytes_to_bignum(msg->public_key->x, sig_file.public_key_x);
    bytes_to_bignum(msg->public_key->y, sig_file.public_key_y);
    
    // Convert signature
    bytes_to_bignum(msg->signature.r, sig_file.sig_r);
    bytes_to_bignum(msg->signature.s, sig_file.sig_s);
    
    // 移除详细输出，在调用处统一处理
    return 1;
}

#include <stdio.h>
#include <string.h>
#include <openssl/rsa.h>
#include <openssl/pem.h>
#include <openssl/err.h>
#include <openssl/bn.h>
#include <locale.h>
#include <windows.h>

#define KEY_LENGTH 2048  // RSA密钥长度（使用大素数）
#define PUB_EXP 65537    // 公钥指数

// 打印错误信息
void print_openssl_error() {
    char err_buf[256];
    ERR_error_string_n(ERR_get_error(), err_buf, sizeof(err_buf));
    printf("OpenSSL错误: %s\n", err_buf);
}

// 打印十六进制数据
void print_hex(const char* label, unsigned char* data, int len) {
    printf("%s (%d bytes): ", label, len);
    for (int i = 0; i < len; i++) {
        printf("%02x", data[i]);
        if ((i + 1) % 32 == 0 && i != len - 1) printf("\n    ");
    }
    printf("\n");
}

// 生成RSA密钥对
RSA* generate_rsa_keypair() {
    RSA* rsa = NULL;
    BIGNUM* bn = NULL;
    
    printf("=== 开始生成RSA密钥对 ===\n");
    printf("密钥长度: %d bits\n", KEY_LENGTH);
    
    // 创建BIGNUM用于公钥指数
    bn = BN_new();
    if (bn == NULL) {
        print_openssl_error();
        return NULL;
    }
    
    if (!BN_set_word(bn, PUB_EXP)) {
        print_openssl_error();
        BN_free(bn);
        return NULL;
    }
    
    // 生成RSA密钥对
    rsa = RSA_new();
    if (rsa == NULL) {
        print_openssl_error();
        BN_free(bn);
        return NULL;
    }
    
    printf("正在生成大素数并构建RSA密钥...\n");
    if (!RSA_generate_key_ex(rsa, KEY_LENGTH, bn, NULL)) {
        print_openssl_error();
        RSA_free(rsa);
        BN_free(bn);
        return NULL;
    }
    
    BN_free(bn);
    printf("密钥对生成成功！\n\n");
    
    return rsa;
}

// 打印RSA密钥信息
void print_rsa_key_info(RSA* rsa) {
    const BIGNUM *n, *e, *d;
    
    RSA_get0_key(rsa, &n, &e, &d);
    
    printf("=== RSA密钥信息 ===\n");
    
    // 打印公钥模数n
    printf("模数 n: ");
    BN_print_fp(stdout, n);
    printf("\n");
    
    // 打印公钥指数e
    printf("公钥指数 e: ");
    BN_print_fp(stdout, e);
    printf("\n");
    
    // 打印私钥指数d (部分显示)
    printf("私钥指数 d: ");
    BN_print_fp(stdout, d);
    printf("\n\n");
}

// 使用公钥加密
int rsa_public_encrypt(RSA* rsa, const unsigned char* plaintext, int plaintext_len,
                       unsigned char* ciphertext) {
    int result = RSA_public_encrypt(plaintext_len, plaintext, ciphertext,
                                    rsa, RSA_PKCS1_OAEP_PADDING);
    if (result == -1) {
        print_openssl_error();
    }
    return result;
}

// 使用私钥解密
int rsa_private_decrypt(RSA* rsa, const unsigned char* ciphertext, int ciphertext_len,
                        unsigned char* decrypted) {
    int result = RSA_private_decrypt(ciphertext_len, ciphertext, decrypted,
                                     rsa, RSA_PKCS1_OAEP_PADDING);
    if (result == -1) {
        print_openssl_error();
    }
    return result;
}

// 将密钥保存到文件
void save_keys_to_files(RSA* rsa) {
    FILE* pub_file = fopen("public_key.pem", "w");
    FILE* priv_file = fopen("private_key.pem", "w");
    
    if (pub_file) {
        PEM_write_RSAPublicKey(pub_file, rsa);
        fclose(pub_file);
        printf("公钥已保存到: public_key.pem\n");
    }
    
    if (priv_file) {
        PEM_write_RSAPrivateKey(priv_file, rsa, NULL, NULL, 0, NULL, NULL);
        fclose(priv_file);
        printf("私钥已保存到: private_key.pem\n");
    }
}

int main() {
    RSA* rsa = NULL;
    const char* plaintext = "plaintext";
    unsigned char ciphertext[4096] = {0};
    unsigned char decrypted[4096] = {0};
    int encrypted_length, decrypted_length;
    
    // 设置控制台编码为UTF-8，解决中文乱码问题
    SetConsoleOutputCP(65001);
    setlocale(LC_ALL, "zh_CN.UTF-8");
    
    printf("========================================\n");
    printf("  RSA加密解密演示程序\n");
    printf("========================================\n\n");
    
    // 1. 生成RSA密钥对
    rsa = generate_rsa_keypair();
    if (rsa == NULL) {
        fprintf(stderr, "密钥生成失败！\n");
        return 1;
    }
    
    // 2. 打印密钥信息
    print_rsa_key_info(rsa);
    
    // 3. 保存密钥到文件
    save_keys_to_files(rsa);
    printf("\n");
    
    // 4. 加密
    printf("=== 加密过程 ===\n");
    printf("明文消息: \"%s\"\n", plaintext);
    printf("明文长度: %zu bytes\n", strlen(plaintext));
    
    encrypted_length = rsa_public_encrypt(rsa, (unsigned char*)plaintext, 
                                         strlen(plaintext), ciphertext);
    
    if (encrypted_length == -1) {
        fprintf(stderr, "加密失败！\n");
        RSA_free(rsa);
        return 1;
    }
    
    printf("加密成功！\n");
    print_hex("密文", ciphertext, encrypted_length);
    printf("\n");
    
    // 5. 解密
    printf("=== 解密过程 ===\n");
    decrypted_length = rsa_private_decrypt(rsa, ciphertext, encrypted_length, decrypted);
    
    if (decrypted_length == -1) {
        fprintf(stderr, "解密失败！\n");
        RSA_free(rsa);
        return 1;
    }
    
    decrypted[decrypted_length] = '\0';  // 添加字符串结束符
    
    printf("解密后的明文: \"%s\"\n", decrypted);
    
    // 6. 验证
    printf("\n=== 验证结果 ===\n");
    if (strcmp((char*)decrypted, plaintext) == 0) {
        printf("验证成功：解密后的明文与原始明文一致！\n");
    } else {
        printf("验证失败：解密后的明文与原始明文不一致！\n");
    }
    
    // 清理
    RSA_free(rsa);
    
    printf("\n========================================\n");
    printf("  程序执行完毕\n");
    printf("========================================\n");
    
    return 0;
}
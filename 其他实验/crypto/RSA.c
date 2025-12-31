#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <string.h>


uint64_t mulmod(uint64_t a, uint64_t b, uint64_t mod) {
    __uint128_t result = (__uint128_t)a * b;
    return (uint64_t)(result % mod);
}

// 快速模幂（a^b mod m）
uint64_t mod_exp(uint64_t base, uint64_t exp, uint64_t mod) {
    uint64_t result = 1;
    base %= mod;
    while (exp > 0) {
        if (exp & 1)
            result = mulmod(result, base, mod);  // 安全乘法
        base = mulmod(base, base, mod);
        exp >>= 1;
    }
    return result;
}

// 模逆：扩展欧几里得算法
uint64_t mod_inverse(uint64_t a, uint64_t m) {
    int64_t t = 0, new_t = 1;
    int64_t r = m, new_r = a;

    while (new_r != 0) {
        int64_t quotient = r / new_r;
        int64_t temp_t = t;
        t = new_t;
        new_t = temp_t - quotient * new_t;

        int64_t temp_r = r;
        r = new_r;
        new_r = temp_r - quotient * new_r;
    }

    if (r > 1) return 0; // 无逆元
    if (t < 0) t += m;

    return (uint64_t)t;
}

// RSA 解密：m = c^d mod n
uint64_t rsa_decrypt(uint64_t ciphertext, uint64_t d, uint64_t n) {
    return mod_exp(ciphertext, d, n);
}

// RSA 签名：s = m^d mod n
uint64_t rsa_sign(uint64_t message, uint64_t d, uint64_t n) {
    return mod_exp(message, d, n);
}

// RSA 验签：m' = s^e mod n 是否等于原文？
int verify_signature(uint64_t signature, uint64_t message, uint64_t e, uint64_t n) {
    uint64_t recovered = mod_exp(signature, e, n);
    return (recovered == message);
}

// 打印明文为字符串（ASCII）
void print_message_as_string(uint64_t message) {
    printf("Decrypted message as characters: ");
    for (int i = sizeof(message) - 1; i >= 0; i--) {
        char ch = (message >> (8 * i)) & 0xFF;
        if (ch >= 32 && ch <= 126)
            printf("%c", ch);
    }
    printf("\n");
}

// RSA 加密：c = m^e mod n
uint64_t rsa_encrypt(uint64_t message, uint64_t e, uint64_t n) {
    return mod_exp(message, e, n);
}

void print_basic_params(uint64_t p, uint64_t q, uint64_t e, uint64_t n, uint64_t phi, uint64_t d) {
    printf("\n========== RSA Basic Parameters ==========\n");
    printf("Prime p: %" PRIu64 "\n", p);
    printf("Prime q: %" PRIu64 "\n", q);
    printf("n = p * q: %" PRIu64 "\n", n);
    printf("phi(n) = (p-1)*(q-1): %" PRIu64 "\n", phi);
    printf("Public exponent e: %" PRIu64 "\n", e);
    printf("Private exponent d: %" PRIu64 "\n", d);
    printf("==========================================\n\n");
}

void test_encryption(uint64_t e, uint64_t n) {
    uint64_t message;
    printf("\n=== Encryption Test ===\n");
    printf("Enter message to encrypt (decimal): ");
    scanf("%" SCNu64, &message);
    
    uint64_t ciphertext = rsa_encrypt(message, e, n);
    printf("Original message: %" PRIu64 "\n", message);
    printf("Encrypted ciphertext: %" PRIu64 "\n", ciphertext);
}

void test_decryption(uint64_t d, uint64_t n) {
    uint64_t ciphertext;
    printf("\n=== Decryption Test ===\n");
    printf("Enter ciphertext to decrypt (decimal): ");
    scanf("%" SCNu64, &ciphertext);
    
    uint64_t plaintext = rsa_decrypt(ciphertext, d, n);
    printf("Ciphertext: %" PRIu64 "\n", ciphertext);
    printf("Decrypted message (decimal): %" PRIu64 "\n", plaintext);
    printf("Decrypted message (hex): 0x%" PRIx64 "\n", plaintext);
    print_message_as_string(plaintext);
}

void test_signing(uint64_t d, uint64_t n) {
    uint64_t message;
    printf("\n=== Signing Test ===\n");
    printf("Enter message to sign (decimal): ");
    scanf("%" SCNu64, &message);
    
    uint64_t signature = rsa_sign(message, d, n);
    printf("Original message: %" PRIu64 "\n", message);
    printf("Signature: %" PRIu64 "\n", signature);
}

void test_verification(uint64_t e, uint64_t n) {
    uint64_t message, signature;
    printf("\n=== Signature Verification Test ===\n");
    printf("Enter original message (decimal): ");
    scanf("%" SCNu64, &message);
    printf("Enter signature (decimal): ");
    scanf("%" SCNu64, &signature);
    
    if (verify_signature(signature, message, e, n)) {
        printf("Signature verification SUCCESSFUL.\n");
        printf("The signature is valid for message %" PRIu64 "\n", message);
    } else {
        printf("Signature verification FAILED.\n");
        printf("The signature is NOT valid for message %" PRIu64 "\n", message);
    }
}

int main() {
    // 给定参数
    uint64_t p = 17;
    uint64_t q = 11;
    uint64_t e = 7;

    // 计算公钥 n 和 phi
    uint64_t n = p * q;
    uint64_t phi = (p - 1) * (q - 1);
    uint64_t d = mod_inverse(e, phi);
    
    if (d == 0) {
        printf("Error: e and phi(n) not coprime, cannot compute modular inverse.\n");
        return -1;
    }
    // 打印基本参数
    print_basic_params(p, q, e, n, phi, d);

    // 主菜单循环
    int choice;
    while (1) {
        printf("\n========== RSA Test Menu ==========\n");
        printf("1. Encryption (加密)\n");
        printf("2. Decryption (解密)\n");
        printf("3. Signing (签名)\n");
        printf("4. Signature Verification (验签)\n");
        printf("0. Exit (退出)\n");
        printf("===================================\n");
        printf("Please select an option: ");
        
        scanf("%d", &choice);
        
        switch (choice) {
            case 1:
                test_encryption(e, n);
                break;
            case 2:
                test_decryption(d, n);
                break;
            case 3:
                test_signing(d, n);
                break;
            case 4:
                test_verification(e, n);
                break;
            case 0:
                printf("\nExiting program. Goodbye!\n");
                return 0;
            default:
                printf("\nInvalid option. Please try again.\n");
        }
    }

    return 0;
}
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
/*
编程实现 RC4序列密码算法的加解密编程，并运行验证。
(1) 从in.txt中读取明文（不少于1KB） ，对其进行加密，输出密文，密文存储在out.txt中。 
(2) 输入（1）中输出的密文，对其进行解密，并验证算法的正确性。
(3) 对如下密文进行解密：
种子：0x313233343536
密文：0x429110004B1235D9075447DA955B2FBACC
*/
uint8_t S[256];
uint8_t R[256];

void init_box(uint8_t* key, int keylen) {
    for(int i=0,j=0;i<256;i++){
        R[i]=key[j];
        S[i] = i;
        j=(j+1)%keylen;
    }
    int j=0;
    for(int i=0;i<256;i++){
        j=(j+S[i]+R[i])%256;
        uint8_t temp=S[i];
        S[i]=S[j];
        S[j]=temp;
    }
}

void func_next_state(int *i,int *j) {
    *i=(*i+1)%256;
    *j=(*j+S[*i])%256;
    uint8_t temp=S[*i];
    S[*i]=S[*j];
    S[*j]=temp;
}

uint8_t RC4_byte(int *i,int *j) {
    return S[(S[*i]+S[*j])%256];
}

void RC4_encrypt_decrypt(uint8_t* input, uint8_t* output, size_t length, uint8_t* key, int keylen) {
    init_box(key, keylen);
    int i=0,j=0;
    uint8_t keystream_byte;
    for(size_t k=0;k<length;k++){
        func_next_state(&i,&j);
        keystream_byte=RC4_byte(&i,&j);
        output[k]=input[k]^keystream_byte;
    }
}

void print_data(const uint8_t* data, size_t length) {
    printf("Data: ");
    for (size_t i = 0; i < length; i++) {
        printf("%02X ", data[i]);
    }
    printf("\n");
    printf("ASCII: ");
    for (size_t i = 0; i < length; i++) {
        printf("%c", data[i]);
    }
    printf("\n");
}

int main() {
    uint8_t key[] = {0x31, 0x32, 0x33, 0x34, 0x35, 0x36};
    uint8_t ciphertext[] = {
        0x42, 0x91, 0x10, 0x00, 0x4B, 0x12, 0x35, 0xD9,
        0x07, 0x54, 0x47, 0xDA, 0x95, 0x5B, 0x2F, 0xBA,
        0xCC
    };
    int keylen = sizeof(key)/sizeof(key[0]);
    int length = sizeof(ciphertext)/sizeof(ciphertext[0]);
    uint8_t* decryptedtext = (uint8_t*)malloc(length);
    RC4_encrypt_decrypt(ciphertext, decryptedtext, length, key, keylen);
    printf("Decrypted Text:\n");    
    print_data(decryptedtext, length);
    RC4_encrypt_decrypt(decryptedtext, decryptedtext, length, key, keylen);
    printf("Re-encrypted Text (should match original ciphertext):\n");
    print_data(decryptedtext, length);
    free(decryptedtext);
    return 0;
}
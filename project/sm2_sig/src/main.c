#ifdef _WIN32
#include <windows.h>
#endif

#include "bn.h"
#include "EC.h"
#include <stdio.h>

// 外部测试函数声明
void test_bn_all();   // 来自test_bn.c
void run_EC_tests();  // 来自test_EC.c
void test_sm2_simple(); // 来自sm2.c - 简单测试
void test_sm2_process(); // 来自sm2.c - 完整流程测试
void test_sm2_file_operations(); // 来自sm2_file.c - 文件操作测试

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    
    printf("\n");
    printf("==========================================\n");
    printf("      SM2 数字签名测试系统\n");
    printf("  SM2 Digital Signature Test System\n");
    printf("==========================================\n");
    printf("\n");
    
    // 运行SM2文件操作测试
    test_sm2_file_operations();
    
    printf("\n");
    printf("==========================================\n");
    printf("          测试全部完成\n");
    printf("==========================================\n");
    printf("\n");
    return 0;
}
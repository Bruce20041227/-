#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdlib.h>
#include <windows.h>
#include <inttypes.h>
#include "bn.h"

/* 计算大数的位长度 */
static size_t bn_bit_length(const BigNum* bn) {
    if (!bn || bn->size == 0) return 0;
    
    // 找到最高非零字
    int i = bn->size - 1;
    while (i >= 0 && bn->data[i] == 0) {
        i--;
    }
    
    if (i < 0) return 0; // 全为0
    
    // 计算最高字的位长度
    uint32_t word = bn->data[i];
    size_t bits = 0;
    while (word > 0) {
        word >>= 1;
        bits++;
    }
    
    return i * 32 + bits;
}

/* 工具函数 */
static void print_bn(const char* label, const BigNum* bn) {
    printf("%s: ", label);
    bn_print_hex(bn);
    printf("\n");
}

static void bn_set_u64(BigNum* bn, uint64_t v) {
    bn_set_zero(bn);
    if (bn->size >= 1) bn->data[0] = (uint32_t)(v & 0xFFFFFFFFu);
    if (bn->size >= 2) bn->data[1] = (uint32_t)(v >> 32);
}

static uint64_t bn_get_u64(const BigNum* bn) {
    uint64_t lo = (bn->size >= 1) ? bn->data[0] : 0;
    uint64_t hi = (bn->size >= 2) ? bn->data[1] : 0;
    return lo | (hi << 32);
}

/* 验证逆元： (a * inv) % mod == 1 */
static void test_inverse_case(const char* a_hex, const char* mod_hex, size_t words) {
    BigNum* a = bn_create(words);
    BigNum* mod = bn_create(words);
    BigNum* inv = bn_create(words);
    BigNum* one = bn_create(words);
    BigNum* prod = bn_create(words);

    bn_set_hex(a, a_hex);
    bn_set_hex(mod, mod_hex);
    bn_set_one(one);

    printf("===== 测试逆元 a=%s  mod=%s =====\n", a_hex, mod_hex);
    int rc = mod_inverse(inv, a, mod);
    printf("mod_inverse 返回值 rc=%d\n", rc);

    printf("计算验证 a * inv %% mod ...\n");
    //打印inv
    print_bn("inv", inv);
    if (rc == 0) {
        int rm = bn_mod_mul(prod, a, inv, mod);
        assert(rm == 0);
        int cmp = bn_cmp(prod, one);
        if (cmp != 0) {
            printf("ERROR: 逆元验证失败\n");
            print_bn("a", a);
            print_bn("mod", mod);
            print_bn("inv", inv);
            print_bn("a*inv%mod", prod);
            assert(0 && "inverse check failed");
        } else {
            print_bn("a", a);
            print_bn("mod", mod);
            print_bn("inv", inv);
            print_bn("a*inv%mod", prod);
            printf("OK: 逆元验证成功\n");
        }
    } else {
        printf("无逆元(可能 gcd(a,mod)!=1)\n");
    }

    bn_destroy(a);
    bn_destroy(mod);
    bn_destroy(inv);
    bn_destroy(one);
    bn_destroy(prod);
}

/* 基础算术测试 */
static void test_basic_arith() {
    size_t words = 2; /* 64 位测试 */
    BigNum* a = bn_create(words);
    BigNum* b = bn_create(words);
    BigNum* mod = bn_create(words);
    BigNum* r = bn_create(words);

    bn_set_u64(a, 10);
    bn_set_u64(b, 15);
    bn_set_u64(mod, 17);

    int ra = bn_mod_add(r, a, b, mod); /* (10+15)%17 = 8 */
    assert(ra == 0);
    assert(bn_get_u64(r) == 8);

    int rs = bn_mod_sub(r, a, b, mod); /* (10-15)%17 = 12 */
    assert(rs == 0);
    assert(bn_get_u64(r) == 12);

    int rm = bn_mod_mul(r, a, b, mod); /* (10*15)%17 = 14 */
    assert(rm == 0);
    assert(bn_get_u64(r) == 14);

    BigNum* q = bn_create(words);
    BigNum* rem = bn_create(words);
    BigNum* A = bn_create(words);
    bn_set_u64(A, 150);                /* 150 / 17 = 8 余 14 */
    int rd = bn_mod_div(q, rem, A, mod);
    assert(rd == 0);
    assert(bn_get_u64(q) == 8);
    assert(bn_get_u64(rem) == 14);

    bn_destroy(a);
    bn_destroy(b);
    bn_destroy(mod);
    bn_destroy(r);
    bn_destroy(q);
    bn_destroy(rem);
    bn_destroy(A);
}

/* 添加大整数逆元测试：
 * 求 a = E5709DCBC5E3016DE93AAF7B364693C3B00B1E51BA8B9BFCD584AB5B73AB7660
 * 在模 m = FFFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFF7203DF6B21C6052B53BBF40939D54123 下的逆
 *
 * 两者都是 64 hex 字符(256 bit)，因此需要 256/32 = 8 个 32-bit word。
 */
static void test_large_inverse() {
    size_t words = 8; /* 256 位 */
    const char* a_hex  = "E5709DCBC5E3016DE93AAF7B364693C3B00B1E51BA8B9BFCD584AB5B73AB7660";
    const char* mod_hex= "FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFF7203DF6B21C6052B53BBF40939D54123";
    test_inverse_case(a_hex, mod_hex, words);
}

/* 还可以添加一些其它大整数样例（例如不同位置有非 F 的随机数） */
static void test_more_large_cases() {
    size_t words = 8;
    /* 例：小随机数放在 256 位空间，用同一个模数测试多个 a */
    const char* mod_hex = "FFFFFFFEEFFFFFFFFFFFFFFFFFFFFFFFF7203DF6B21C6052B53BBF40939D54123";
    test_inverse_case("0000000000000000000000000000000000000000000000000000000000000002", mod_hex, words);
    test_inverse_case("0000000000000000000000000000000000000000000000000000000000000003", mod_hex, words);
    test_inverse_case("0000000000000000000000000000000000000000000000000000000000000010", mod_hex, words);
    test_inverse_case("FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF00000000000000000000000000000001", mod_hex, words);
}

int main(void) {
    // 设置控制台为UTF-8编码
    SetConsoleOutputCP(65001);
    
    /* 基础算术测试 */
    test_basic_arith();

    /* 小整数逆元示例 */
    test_inverse_case("0000000000000003", "0000000000000011", 2); /* a=3, mod=17 */

    test_inverse_case("0000000000000005", "0000000000000017", 2); /* a=5, mod=23 */

    test_inverse_case("0000000000000006", "0000000000000015", 2); /* a=6, mod=21 (无逆) */

    /* 扩展到 128 位空间(只是用小值嵌入) */
    test_inverse_case("0000000000000003", "0000000000000011", 4);

    /* 大整数逆元测试 */
    test_large_inverse();

    /* 更多大整数样例 */
    test_more_large_cases();

    printf("所有测试执行完毕。\n");
    return 0;
}
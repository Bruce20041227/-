#include "bn.h"
#include "sm2.h"

#define BN_SIZE 4  // 128位大数

int main() {
    BigNum* a = bn_create(BN_SIZE);
    BigNum* b = bn_create(BN_SIZE);
    BigNum* mod = bn_create(BN_SIZE);
    BigNum* result = bn_create(BN_SIZE);

    printf("=== test ===\n");
    test();
    
    bn_destroy(a);
    bn_destroy(b);
    bn_destroy(mod);
    bn_destroy(result);
    
    return 0;
}
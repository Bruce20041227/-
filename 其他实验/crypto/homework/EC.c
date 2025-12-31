#include "bn.h"
#include "sm2.h"
#include "EC.h"

void sm3(const uint8_t *data, size_t len, uint8_t digest[32]);

//推荐使用256位素域GF(p)上的椭圆曲线：y^2= x^3+ a*x + b (mod p)
void EC_point_add(BigNum *x1, BigNum *y1, BigNum *x2, BigNum *y2, BigNum *a, BigNum * b, BigNum *p, BigNum *x3, BigNum *y3){
    BigNum *x_3 = bn_create(x1->size);
    BigNum *y_3 = bn_create(x1->size);

    BigNum *lambda = bn_create(x1->size);
    BigNum *temp1 = bn_create(x1->size);
    BigNum *temp2 = bn_create(x1->size);
    BigNum *inv = bn_create(x1->size);
    BigNum *three = bn_create(x1->size);
    BigNum *two = bn_create(x1->size);
    bn_set_zero(three);
    three->data[0] = 3;
    bn_set_zero(two);
    two->data[0] = 2;

    if(bn_cmp(x1, x2) == 0 && bn_cmp(y1, y2) == 0){
        // λ = (3*x1^2 + a) / (2*y1) mod p
        bn_mod_mul(temp1, x1, x1, p); // x1^2
        //printf("x1^2: "); bn_print_hex(temp1); printf("\n");
        bn_mod_mul(temp1, temp1, three, p); // 3*x1^2
        //printf("3*x1^2: "); bn_print_hex(temp1); printf("\n");
        bn_mod_add(temp1, temp1, a, p); // 3*x1^2 + a
        bn_mod_mul(temp2, y1, two, p); // 2*y1
        //printf("2*y1: "); bn_print_hex(temp2); printf("\n");
        mod_inverse(inv, temp2, p); // (2*y1)^-1
        bn_mod_mul(lambda, temp1, inv, p); // λ
    } else {
        // λ = (y2 - y1) / (x2 - x1) mod p
        bn_mod_sub(temp1, y2, y1, p); // y2 - y1
        bn_mod_sub(temp2, x2, x1, p); // x2 - x1
        mod_inverse(inv, temp2, p); // (x2 - x1)^-1
        bn_mod_mul(lambda, temp1, inv, p); // λ
    }
    // x3 = λ^2 - x1 - x2 mod p
    bn_mod_mul(temp1, lambda, lambda, p); // λ^2
    bn_mod_sub(temp1, temp1, x1, p); // λ^2 - x1
    bn_mod_sub(x_3, temp1, x2, p); // x3 = λ^2 - x1 - x2 mod p
    // y3 = λ*(x1 - x3) - y1 mod p
    bn_mod_sub(temp1, x1, x_3, p); // x1 - x3   
    bn_mod_mul(temp1, lambda, temp1, p); // λ*(x1 - x3)
    bn_mod_sub(y_3, temp1, y1, p); // y3 = λ*(x1 - x3) - y1 mod p
    // 清理资源
    bn_copy(x3, x_3);
    bn_copy(y3, y_3);
    bn_destroy(x_3);
    bn_destroy(y_3);
    bn_destroy(lambda);
    bn_destroy(temp1);
    bn_destroy(temp2);
    bn_destroy(inv);
}

void EC_point_double(BigNum *x1, BigNum *y1, BigNum *a, BigNum * b, BigNum *p, BigNum *x3, BigNum *y3){
    EC_point_add(x1, y1, x1, y1, a, b, p, x3, y3);
}

void EC_point_mul(BigNum *x1, BigNum *y1, BigNum *multiplier, BigNum *a, BigNum * b, BigNum *p, BigNum *x3, BigNum *y3){//利用快速幂算法实现多次点加
    BigNum *x_res = bn_create(x1->size);
    BigNum *y_res = bn_create(y1->size);
    BigNum* temp_multiplier = bn_create(multiplier->size);
    bn_copy(temp_multiplier, multiplier);
    bn_set_zero(x_res);
    bn_set_zero(y_res);
    int first_point = 1;

    BigNum *x_temp = bn_create(x1->size);
    BigNum *y_temp = bn_create(y1->size);
    bn_copy(x_temp, x1);
    bn_copy(y_temp, y1);

    BigNum* zero = bn_create(multiplier->size);
    bn_set_zero(zero);

    while(bn_cmp(multiplier, zero) > 0){
        if(multiplier->data[0] % 2 == 1){
            if(first_point){
                bn_copy(x_res, x_temp);
                bn_copy(y_res, y_temp);
                first_point = 0;
            } else {
                EC_point_add(x_res, y_res, x_temp, y_temp, a, b, p, x_res, y_res);
            }
        }
        EC_point_double(x_temp, y_temp, a, b, p, x_temp, y_temp);
        bn_rshift1(multiplier);
    }
    bn_copy(x3, x_res);
    bn_copy(y3, y_res);
    bn_copy(multiplier, temp_multiplier);
    bn_destroy(temp_multiplier);
    bn_destroy(x_res);
    bn_destroy(y_res);
    bn_destroy(x_temp);
    bn_destroy(y_temp);
}
#include "bn.h"
#include "EC.h"

void init_EC_curve(EC_Curve* curve, const char* a_hex, const char* b_hex, const char* p_hex, const char* Gx_hex, const char* Gy_hex, const char* n_hex) {
    curve->a = bn_create(8);
    curve->b = bn_create(8);
    curve->p = bn_create(8);
    curve->G = (Point*)malloc(sizeof(Point));
    curve->G->x = bn_create(8);
    curve->G->y = bn_create(8);
    curve->n = bn_create(8);

    bn_set_hex(curve->a, a_hex);
    bn_set_hex(curve->b, b_hex);
    bn_set_hex(curve->p, p_hex);
    bn_set_hex(curve->G->x, Gx_hex);
    bn_set_hex(curve->G->y, Gy_hex);
    bn_set_hex(curve->n, n_hex);
}

// 创建椭圆曲线点
Point* create_point() {
    Point* p = (Point*)malloc(sizeof(Point));
    if (p) {
        p->x = bn_create(8);
        p->y = bn_create(8);
    }
    return p;
}

// 销毁椭圆曲线点
void destroy_point(Point* p) {
    if (p) {
        if (p->x) bn_destroy(p->x);
        if (p->y) bn_destroy(p->y);
        free(p);
    }
}

void copy_point(Point* dst, const Point* src) {
    if (dst && src) {
        bn_copy(dst->x, src->x);
        bn_copy(dst->y, src->y);
    }
}

int is_point_at_infinity(const Point* p) {
    return (p && bn_is_zero(p->x) && bn_is_zero(p->y));
}

void set_point_at_infinity(Point* p) {
    if (p) {
        bn_set_zero(p->x);
        bn_set_zero(p->y);
    }
}

// 销毁椭圆曲线
void destroy_EC_curve(EC_Curve* curve) {
    if (curve) {
        if (curve->a) bn_destroy(curve->a);
        if (curve->b) bn_destroy(curve->b);
        if (curve->p) bn_destroy(curve->p);
        if (curve->G) destroy_point(curve->G);
        if (curve->n) bn_destroy(curve->n);
    }
}

void EC_point_add(Point *result, const Point *P, const Point *Q, const EC_Curve *curve) {
    if (!result || !P || !Q || !curve) {
        return;
    }
    
    BigNum* lambda = bn_create(curve->p->size);
    BigNum* temp1 = bn_create(curve->p->size);
    BigNum* temp2 = bn_create(curve->p->size);
    BigNum* temp3 = bn_create(curve->p->size);
    BigNum* three = bn_create(curve->p->size);
    BigNum* two = bn_create(curve->p->size);
    
    if (!lambda || !temp1 || !temp2 || !temp3 || !three || !two) {
        return;
    }
    
    bn_set_hex(three, "3");
    bn_set_hex(two, "2");
    
    if(bn_cmp(P->x, Q->x) == 0 && bn_cmp(P->y, Q->y) == 0) {
        bn_mod_mul(temp1, P->x, P->x, curve->p);
        bn_mod_mul(temp1, temp1, three, curve->p);
        bn_mod_add(temp1, temp1, curve->a, curve->p);
        bn_mod_mul(temp2, two, P->y, curve->p);
        
        if (mod_inverse(temp3, temp2, curve->p) != 0) {
            goto cleanup;
        }
        
        bn_mod_mul(lambda, temp1, temp3, curve->p);

    } else {
        bn_mod_sub(temp1, Q->y, P->y, curve->p);
        bn_mod_sub(temp2, Q->x, P->x, curve->p);
        
        if (mod_inverse(temp3, temp2, curve->p) != 0) {
            goto cleanup;
        }
        
        bn_mod_mul(lambda, temp1, temp3, curve->p);
    }
    
    bn_mod_mul(temp1, lambda, lambda, curve->p);
    bn_mod_sub(temp1, temp1, P->x, curve->p);
    bn_mod_sub(temp1, temp1, Q->x, curve->p);
    
    bn_mod_sub(temp2, P->x, temp1, curve->p);
    bn_mod_mul(temp2, lambda, temp2, curve->p);
    bn_mod_sub(temp3, temp2, P->y, curve->p);
    
    bn_copy(result->x, temp1);
    bn_copy(result->y, temp3);
    
cleanup:
    bn_destroy(lambda);
    bn_destroy(temp1);
    bn_destroy(temp2);
    bn_destroy(temp3);
    bn_destroy(three);
    bn_destroy(two);
}

void EC_point_mul(Point *result, const Point *P, const BigNum *k, const EC_Curve *curve) {
    if (!result || !P || !k || !curve) return;
    
    if (bn_is_zero(k)) {
        set_point_at_infinity(result);
        return;
    }
    
    if (is_point_at_infinity(P)) {
        set_point_at_infinity(result);
        return;
    }
    
    Point* temp = create_point();
    Point* acc = create_point();
    
    if (!temp || !acc) {
        if (temp) destroy_point(temp);
        if (acc) destroy_point(acc);
        return;
    }
    
    copy_point(temp, P);
    set_point_at_infinity(acc);
    
    for (size_t i = 0; i < k->size; i++) {
        uint32_t word = k->data[i];
        for (int bit = 0; bit < 32; bit++) {
            if (word & (1U << bit)) {
                if (is_point_at_infinity(acc)) {
                    copy_point(acc, temp);
                } else {
                    EC_point_add(acc, acc, temp, curve);
                }
            }
            
            if (!(i == k->size - 1 && bit == 31)) {
                EC_point_add(temp, temp, temp, curve);
            }
        }
    }
    
    copy_point(result, acc);
    destroy_point(temp);
    destroy_point(acc);
}


void EC_point_mul_montgomery(Point *result, const Point *P, const BigNum *k, const EC_Curve *curve) {
    if (!result || !P || !k || !curve) return;
    
    if (bn_is_zero(k) || is_point_at_infinity(P)) {
        set_point_at_infinity(result);
        return;
    }
    
    // 使用简单的二进制方法，但从最高位开始（与标准方法方向相反）
    Point* temp = create_point();
    Point* acc = create_point();
    
    if (!temp || !acc) {
        if (temp) destroy_point(temp);
        if (acc) destroy_point(acc);
        return;
    }
    
    set_point_at_infinity(acc);
    
    int highest_word = k->size - 1;
    while (highest_word > 0 && k->data[highest_word] == 0) {
        highest_word--;
    }
    
    uint32_t word = k->data[highest_word];
    int highest_bit = 31;
    while (highest_bit > 0 && !(word & (1U << highest_bit))) {
        highest_bit--;
    }
    
    for (int i = highest_word; i >= 0; i--) {
        uint32_t w = k->data[i];
        int start_bit = (i == highest_word) ? highest_bit : 31;
        
        for (int bit = start_bit; bit >= 0; bit--) {
            if (!is_point_at_infinity(acc)) {
                EC_point_add(acc, acc, acc, curve);
            }
            
            if (w & (1U << bit)) {
                if (is_point_at_infinity(acc)) {
                    copy_point(acc, P);
                } else {
                    EC_point_add(acc, acc, P, curve);
                }
            }
        }
    }
    
    copy_point(result, acc);
    destroy_point(temp);
    destroy_point(acc);
}
#ifndef EC_H
#define EC_H

#include "bn.h"
#include <stdlib.h>

typedef struct {
    BigNum* x;
    BigNum* y;
} Point;

typedef struct {
    BigNum* a;      // 椭圆曲线参数a
    BigNum* b;      // 椭圆曲线参数b
    BigNum* p;      // 定义域素数p
    Point* G;       // 基点G
    BigNum* n;      // 基点阶n
} EC_Curve;

// 椭圆曲线函数声明
void init_EC_curve(EC_Curve* curve, const char* a_hex, const char* b_hex, const char* p_hex, const char* Gx_hex, const char* Gy_hex, const char* n_hex);
void EC_point_add(Point *result, const Point *P, const Point *Q, const EC_Curve *curve);
void EC_point_mul(Point *result, const Point *P, const BigNum *k, const EC_Curve *curve);
void EC_point_mul_montgomery(Point *result, const Point *P, const BigNum *k, const EC_Curve *curve);
Point* create_point();
void destroy_point(Point* p);
void destroy_EC_curve(EC_Curve* curve);
void copy_point(Point* dst, const Point* src);
int is_point_at_infinity(const Point* p);
void set_point_at_infinity(Point* p);

#endif // EC_H
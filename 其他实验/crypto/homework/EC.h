#include "bn.h"
void EC_point_add(BigNum *x1, BigNum *y1, BigNum *x2, BigNum *y2, BigNum *a, BigNum * b, BigNum *p, BigNum *x3, BigNum *y3);
void EC_point_mul(BigNum *x1, BigNum *y1, BigNum *multiplier, BigNum *a, BigNum * b, BigNum *p, BigNum *x3, BigNum *y3);
void EC_point_double(BigNum *x1, BigNum *y1, BigNum *a, BigNum * b, BigNum *p, BigNum *x3, BigNum *y3);
void sm3(const uint8_t *data, size_t len, uint8_t digest[32]);
#include "bn.h"

extern int (*sm2_log_printf)(const char* format, ...);
#define printf sm2_log_printf

BigNum* bn_create(size_t size) {
    BigNum* bn = (BigNum*)malloc(sizeof(BigNum));
    if (!bn) return NULL;
    
    bn->data = (uint32_t*)calloc(size, sizeof(uint32_t));
    if (!bn->data) {
        free(bn);
        return NULL;
    }
    bn->size = size;
    return bn;
}

void bn_destroy(BigNum* bn) {
    if (bn) {
        if (bn->data) {
            free(bn->data);
        }
        free(bn);
    }
}

void bn_from_hex(BigNum* bn, const char* hex) {
    bn_set_hex(bn, hex);
}

void bn_set_hex(BigNum* bn, const char* hex) {
    if (!bn || !hex) return;
    
    bn_set_zero(bn);
    
    if (hex[0] == '0' && (hex[1] == 'x' || hex[1] == 'X')) {
        hex += 2;
    }
    
    size_t len = strlen(hex);
    if (len == 0) return;
    
    size_t word_idx = 0;
    for (int i = (int)len - 1; i >= 0 && word_idx < bn->size; i -= 8) {
        uint32_t word = 0;
        int start = (i - 7) > 0 ? (i - 7) : 0;
        
        for (int j = start; j <= i; j++) {
            word <<= 4;
            char c = hex[j];
            if (c >= '0' && c <= '9') {
                word |= (c - '0');
            } else if (c >= 'a' && c <= 'f') {
                word |= (c - 'a' + 10);
            } else if (c >= 'A' && c <= 'F') {
                word |= (c - 'A' + 10);
            }
        }
        bn->data[word_idx++] = word;
    }
}

void bn_print_hex(const BigNum* bn) {
    if (!bn) return;
    
    int i = bn->size - 1;
    while (i > 0 && bn->data[i] == 0) {
        i--;
    }
    
    printf("%x", bn->data[i]);
    
    for (i--; i >= 0; i--) {
        printf("%08x", bn->data[i]);
    }
}

void bn_to_hex(const BigNum* bn, char* hex, size_t hex_size) {
    if (!bn || !hex || hex_size == 0) return;
    
    int i = bn->size - 1;
    while (i > 0 && bn->data[i] == 0) {
        i--;
    }
    
    size_t pos = 0;
    pos += snprintf(hex + pos, hex_size - pos, "%x", bn->data[i]);
    
    for (i--; i >= 0 && pos < hex_size; i--) {
        pos += snprintf(hex + pos, hex_size - pos, "%08x", bn->data[i]);
    }
}

void bn_set_zero(BigNum* bn) {
    if (bn && bn->data) {
        memset(bn->data, 0, bn->size * sizeof(uint32_t));
    }
}

void bn_set_one(BigNum* bn) {
    if (bn && bn->data) {
        bn_set_zero(bn);
        bn->data[0] = 1;
    }
}

int bn_is_zero(const BigNum* bn) {
    if (!bn || !bn->data) return 1;
    
    for (size_t i = 0; i < bn->size; i++) {
        if (bn->data[i] != 0) return 0;
    }
    return 1;
}

int bn_cmp(const BigNum* a, const BigNum* b) {
    if (!a || !b) return 0;
    
    size_t max_size = a->size > b->size ? a->size : b->size;
    
    for (int i = max_size - 1; i >= 0; i--) {
        uint32_t a_val = i < (int)a->size ? a->data[i] : 0;
        uint32_t b_val = i < (int)b->size ? b->data[i] : 0;
        
        if (a_val > b_val) return 1;
        if (a_val < b_val) return -1;
    }
    return 0;
}

void bn_copy(BigNum* dst, const BigNum* src) {
    if (!dst || !src) return;
    
    size_t min_size = dst->size < src->size ? dst->size : src->size;
    memcpy(dst->data, src->data, min_size * sizeof(uint32_t));
    
    if (dst->size > src->size) {
        memset(dst->data + src->size, 0, (dst->size - src->size) * sizeof(uint32_t));
    }
}

void bn_add(BigNum* result, const BigNum* a, const BigNum* b) {
    if (!result || !a || ! b) return;
    
    uint64_t carry = 0;
    size_t max_size = a->size > b->size ?  a->size : b->size;
    if (max_size > result->size) max_size = result->size;
    
    for (size_t i = 0; i < max_size; i++) {
        uint64_t a_val = i < a->size ?  a->data[i] : 0;
        uint64_t b_val = i < b->size ?  b->data[i] : 0;
        uint64_t sum = a_val + b_val + carry;
        
        result->data[i] = (uint32_t)sum;
        carry = sum >> 32;
    }
}

void bn_sub(BigNum* result, const BigNum* a, const BigNum* b) {
    if (!result || !a || !b) return;
    
    uint32_t borrow = 0;
    size_t max_size = a->size > b->size ? a->size : b->size;
    if (max_size > result->size) max_size = result->size;
    
    for (size_t i = 0; i < max_size; i++) {
        uint32_t a_val = i < a->size ? a->data[i] : 0;
        uint32_t b_val = i < b->size ? b->data[i] : 0;
        
        uint64_t temp = (uint64_t)a_val - (uint64_t)b_val;
        uint64_t diff = temp - borrow;
        
        borrow = 0;
        if (a_val < b_val) borrow = 1;
        if (diff > temp) borrow = 1;
        
        result->data[i] = (uint32_t)diff;
    }
    
    for (size_t i = max_size; i < result->size; i++) {
        result->data[i] = 0;
    }
}

void bn_lshift1(BigNum* a) {
    if (!a || !a->data) return;
    
    uint32_t carry = 0;
    for (size_t i = 0; i < a->size; i++) {
        uint32_t new_carry = (a->data[i] >> 31) & 1;
        a->data[i] = (a->data[i] << 1) | carry;
        carry = new_carry;
    }
}

void bn_rshift1(BigNum* a) {
    if (!a || !a->data) return;
    
    uint32_t carry = 0;
    for (int i = a->size - 1; i >= 0; i--) {
        uint32_t new_carry = (a->data[i] & 1) << 31;
        a->data[i] = (a->data[i] >> 1) | carry;
        carry = new_carry;
    }
}

int bn_div(BigNum* quotient, BigNum* remainder, const BigNum* a, const BigNum* b) {
    if (! a || !b || bn_is_zero(b)) return -1;
    
    if (quotient) bn_set_zero(quotient);
    
    if (bn_cmp(a, b) < 0) {
        if (remainder) bn_copy(remainder, a);
        return 0;
    }
    
    size_t temp_size = (a->size > b->size ?  a->size : b->size) + 1;
    BigNum* temp_remainder = bn_create(temp_size);
    BigNum* temp_divisor = bn_create(temp_size);
    
    if (! temp_remainder || !temp_divisor) {
        bn_destroy(temp_remainder);
        bn_destroy(temp_divisor);
        return -1;
    }
    
    bn_copy(temp_remainder, a);
    bn_copy(temp_divisor, b);
    
    int shift = 0;
    while (bn_cmp(temp_divisor, temp_remainder) < 0) {
        if (temp_divisor->data[temp_divisor->size - 1] & 0x80000000) {
            break;
        }
        bn_lshift1(temp_divisor);
        shift++;
    }
    
    if (bn_cmp(temp_divisor, temp_remainder) > 0) {
        bn_rshift1(temp_divisor);
        shift--;
    }
    
    for (int i = shift; i >= 0; i--) {
        if (bn_cmp(temp_remainder, temp_divisor) >= 0) {
            bn_sub(temp_remainder, temp_remainder, temp_divisor);
            if (quotient && (i / 32) < (int)quotient->size) {
                quotient->data[i / 32] |= (1U << (i % 32));
            }
        }
        if (i > 0) {
            bn_rshift1(temp_divisor);
        }
    }
    
    if (remainder) {
        bn_copy(remainder, temp_remainder);
    }
    
    bn_destroy(temp_remainder);
    bn_destroy(temp_divisor);
    
    return 0;
}

int bn_mod_div(BigNum* quotient, BigNum* remainder, const BigNum* a, const BigNum* mod) {
    return bn_div(quotient, remainder, a, mod);
}

int bn_mod_add(BigNum* result, const BigNum* a, const BigNum* b, const BigNum* mod) {
    if (!result || !a || ! b || !mod) return -1;
    
    uint64_t carry = 0;
    size_t max_size = a->size > b->size ? a->size : b->size;
    max_size = max_size > mod->size ? max_size : mod->size;
    
    BigNum* temp = bn_create(max_size + 1);
    if (!temp) return -1;
    
    for (size_t i = 0; i < max_size; i++) {
        uint64_t a_val = i < a->size ? a->data[i] : 0;
        uint64_t b_val = i < b->size ?  b->data[i] : 0;
        uint64_t sum = a_val + b_val + carry;
        
        temp->data[i] = (uint32_t)sum;
        carry = sum >> 32;
    }
    if (max_size < temp->size) {
        temp->data[max_size] = (uint32_t)carry;
    }
    
    if (bn_cmp(temp, mod) >= 0) {
        bn_sub(result, temp, mod);
    } else {
        bn_copy(result, temp);
    }
    
    bn_destroy(temp);
    return 0;
}

int bn_mod_sub(BigNum* result, const BigNum* a, const BigNum* b, const BigNum* mod) {
    if (! result || !a || !b || !mod) return -1;
    
    BigNum* b_mod = bn_create(mod->size);
    BigNum* a_mod = bn_create(mod->size);
    BigNum* temp = bn_create(mod->size + 1);
    
    if (!b_mod || !a_mod || !temp) {
        bn_destroy(b_mod);
        bn_destroy(a_mod);
        bn_destroy(temp);
        return -1;
    }
    
    bn_div(NULL, b_mod, b, mod);
    
    bn_div(NULL, a_mod, a, mod);
    
    bn_sub(temp, mod, b_mod);
    bn_mod_add(result, temp, a_mod, mod);
    
    bn_destroy(b_mod);
    bn_destroy(a_mod);
    bn_destroy(temp);
    
    return 0;
}

int bn_mod_mul(BigNum* result, const BigNum* a, const BigNum* b, const BigNum* mod) {
    if (!result || !a || ! b || !mod) return -1;
    
    size_t temp_size = a->size + b->size + 1;
    BigNum* temp = bn_create(temp_size);
    if (!temp) return -1;
    
    bn_set_zero(temp);
    
    for (size_t i = 0; i < a->size; i++) {
        if (a->data[i] == 0) continue;
        
        uint64_t carry = 0;
        for (size_t j = 0; j < b->size; j++) {
            size_t idx = i + j;
            if (idx >= temp->size) break;
            
            uint64_t prod = (uint64_t)a->data[i] * (uint64_t)b->data[j];
            uint64_t sum = (uint64_t)temp->data[idx] + prod + carry;
            
            temp->data[idx] = (uint32_t)sum;
            carry = sum >> 32;
        }
        
        size_t idx = i + b->size;
        if (idx < temp->size && carry > 0) {
            uint64_t sum = (uint64_t)temp->data[idx] + carry;
            temp->data[idx] = (uint32_t)sum;
            carry = sum >> 32;
            
            idx++;
            while (carry > 0 && idx < temp->size) {
                sum = (uint64_t)temp->data[idx] + carry;
                temp->data[idx] = (uint32_t)sum;
                carry = sum >> 32;
                idx++;
            }
        }
    }
    
    BigNum* remainder = bn_create(temp_size);
    BigNum* quotient = bn_create(temp_size);
    
    if (!remainder || !quotient) {
        bn_destroy(temp);
        bn_destroy(remainder);
        bn_destroy(quotient);
        return -1;
    }
    
    int ret = bn_div(quotient, remainder, temp, mod);
    
    if (ret == 0) {
        bn_copy(result, remainder);
    }
    
    bn_destroy(temp);
    bn_destroy(remainder);
    bn_destroy(quotient);
    
    return ret;
}

int mod_inverse(BigNum* result, const BigNum* a, const BigNum* mod) {
    if (!result || !a || !mod) return -1;
    
    BigNum* t = bn_create(mod->size + 1);
    BigNum* newt = bn_create(mod->size + 1);
    BigNum* r = bn_create(mod->size + 1);
    BigNum* newr = bn_create(mod->size + 1);
    BigNum* temp = bn_create(mod->size + 2);
    BigNum* quotient = bn_create(mod->size + 1);
    BigNum* remainder = bn_create(mod->size + 1);
    
    if (!t || ! newt || !r || !newr || !temp || !quotient || !remainder) {
        bn_destroy(t); bn_destroy(newt); bn_destroy(r); bn_destroy(newr);
        bn_destroy(temp); bn_destroy(quotient); bn_destroy(remainder);
        return -1;
    }
    
    bn_set_zero(t);
    bn_set_one(newt);
    bn_copy(r, mod);
    bn_copy(newr, a);
    
    while (! bn_is_zero(newr)) {
        bn_div(quotient, remainder, r, newr);
        
        bn_mod_mul(temp, quotient, newt, mod);
        BigNum* old_t = bn_create(mod->size + 1);
        bn_copy(old_t, t);
        bn_copy(t, newt);
        
        if (bn_cmp(old_t, temp) >= 0) {
            bn_sub(newt, old_t, temp);
        } else {
            bn_sub(newt, mod, temp);
            bn_mod_add(newt, newt, old_t, mod);
        }
        bn_destroy(old_t);
        
        BigNum* old_r = bn_create(mod->size + 1);
        bn_copy(old_r, r);
        bn_copy(r, newr);
        bn_copy(newr, remainder);
        bn_destroy(old_r);
    }
    
    BigNum* one = bn_create(1);
    bn_set_one(one);
    int r_is_one = (bn_cmp(r, one) == 0);
    bn_destroy(one);
    
    if (! r_is_one && ! bn_is_zero(r)) {
        bn_destroy(t); bn_destroy(newt); bn_destroy(r); bn_destroy(newr);
        bn_destroy(temp); bn_destroy(quotient); bn_destroy(remainder);
        return -1;
    }
    
    bn_copy(result, t);
    
    bn_destroy(t); bn_destroy(newt); bn_destroy(r); bn_destroy(newr);
    bn_destroy(temp); bn_destroy(quotient); bn_destroy(remainder);
    
    return 0;
}

void bn_from_32_to_8(BigNum* bn32, uint8_t* bn8, size_t bn8_size) {
    size_t total_bytes = bn32->size * sizeof(uint32_t);
    if (bn8_size < total_bytes) {
        fprintf(stderr, "Output byte array too small\n");
        return;
    }
    for (size_t i = 0; i < total_bytes; i++) {
        bn8[total_bytes - 1 - i] = (uint8_t)(bn32->data[i / 4] >> (8 * (i % 4)) & 0xFF);
    }
}
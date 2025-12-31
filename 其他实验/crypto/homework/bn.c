#include "bn.h"

// 创建大数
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

// 销毁大数
void bn_destroy(BigNum* bn) {
    if (bn) {
        if (bn->data) {
            free(bn->data);
        }
        free(bn);
    }
}

// 从十六进制字符串初始化大数
void bn_from_hex(BigNum* bn, const char* hex) {
    bn_set_hex(bn, hex);
}

// 设置大数为十六进制字符串值
void bn_set_hex(BigNum* bn, const char* hex) {
    if (!bn || !hex) return;
    
    bn_set_zero(bn);
    
    // 跳过前导 "0x" 或 "0X"
    if (hex[0] == '0' && (hex[1] == 'x' || hex[1] == 'X')) {
        hex += 2;
    }
    
    size_t len = strlen(hex);
    if (len == 0) return;
    
    // 从右往左处理，每8个十六进制字符组成一个32位字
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

// 打印大数的十六进制表示
void bn_print_hex(const BigNum* bn) {
    if (!bn) return;
    
    // 找到最高位非零字
    int i = bn->size - 1;
    while (i > 0 && bn->data[i] == 0) {
        i--;
    }
    
    // 打印最高位字（不含前导零）
    printf("%x", bn->data[i]);
    
    // 打印剩余的字（含前导零）
    for (i--; i >= 0; i--) {
        printf("%08x", bn->data[i]);
    }
}

// 将大数转换为十六进制字符串
void bn_to_hex(const BigNum* bn, char* hex, size_t hex_size) {
    if (!bn || !hex || hex_size == 0) return;
    
    // 找到最高位非零字
    int i = bn->size - 1;
    while (i > 0 && bn->data[i] == 0) {
        i--;
    }
    
    size_t pos = 0;
    // 转换最高位字（不含前导零）
    pos += snprintf(hex + pos, hex_size - pos, "%x", bn->data[i]);
    
    // 转换剩余的字（含前导零）
    for (i--; i >= 0 && pos < hex_size; i--) {
        pos += snprintf(hex + pos, hex_size - pos, "%08x", bn->data[i]);
    }
}

// 设置大数为0
void bn_set_zero(BigNum* bn) {
    if (bn && bn->data) {
        memset(bn->data, 0, bn->size * sizeof(uint32_t));
    }
}

// 设置大数为1
void bn_set_one(BigNum* bn) {
    if (bn && bn->data) {
        bn_set_zero(bn);
        bn->data[0] = 1;
    }
}

// 判断大数是否为0
int bn_is_zero(const BigNum* bn) {
    if (!bn || !bn->data) return 1;
    
    for (size_t i = 0; i < bn->size; i++) {
        if (bn->data[i] != 0) return 0;
    }
    return 1;
}

// 比较两个大数 返回: -1 (a<b), 0 (a==b), 1 (a>b)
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

// 复制大数
void bn_copy(BigNum* dst, const BigNum* src) {
    if (!dst || !src) return;
    
    size_t min_size = dst->size < src->size ? dst->size : src->size;
    memcpy(dst->data, src->data, min_size * sizeof(uint32_t));
    
    // 如果目标更大，清零剩余部分
    if (dst->size > src->size) {
        memset(dst->data + src->size, 0, (dst->size - src->size) * sizeof(uint32_t));
    }
}

// 大数加法 result = a + b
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

// 大数减法 result = a - b (假设 a >= b)
void bn_sub(BigNum* result, const BigNum* a, const BigNum* b) {
    if (!result || !a || !b) return;
    
    uint32_t borrow = 0;
    size_t max_size = a->size > b->size ? a->size : b->size;
    if (max_size > result->size) max_size = result->size;
    
    for (size_t i = 0; i < max_size; i++) {
        uint32_t a_val = i < a->size ? a->data[i] : 0;
        uint32_t b_val = i < b->size ? b->data[i] : 0;
        
        // 第一步：a_val - b_val
        uint64_t temp = (uint64_t)a_val - (uint64_t)b_val;
        
        // 第二步：再减去借位
        uint64_t diff = temp - borrow;
        
        // 计算新的借位
        // 如果 a_val < b_val，则 temp 会是负数（在无符号下是大数），此时需要借位
        // 如果 temp < borrow，则 diff 会溢出，也需要借位
        borrow = 0;
        if (a_val < b_val) borrow = 1;
        if (diff > temp) borrow = 1;
        
        result->data[i] = (uint32_t)diff;
    }
    
    // 清零结果数组中超出max_size的部分
    for (size_t i = max_size; i < result->size; i++) {
        result->data[i] = 0;
    }
}

// 左移1位
void bn_lshift1(BigNum* a) {
    if (!a || !a->data) return;
    
    uint32_t carry = 0;
    for (size_t i = 0; i < a->size; i++) {
        uint32_t new_carry = (a->data[i] >> 31) & 1;
        a->data[i] = (a->data[i] << 1) | carry;
        carry = new_carry;
    }
}

// 右移1位
void bn_rshift1(BigNum* a) {
    if (!a || !a->data) return;
    
    uint32_t carry = 0;
    for (int i = a->size - 1; i >= 0; i--) {
        uint32_t new_carry = (a->data[i] & 1) << 31;
        a->data[i] = (a->data[i] >> 1) | carry;
        carry = new_carry;
    }
}

// 大数除法 quotient = a / b, remainder = a % b
int bn_div(BigNum* quotient, BigNum* remainder, const BigNum* a, const BigNum* b) {
    if (! a || !b || bn_is_zero(b)) return -1;
    
    if (quotient) bn_set_zero(quotient);
    
    if (bn_cmp(a, b) < 0) {
        // a < b, 商为0，余数为a
        if (remainder) bn_copy(remainder, a);
        return 0;
    }
    
    // 创建足够大的临时变量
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
    
    // 找到需要左移的位数
    int shift = 0;
    while (bn_cmp(temp_divisor, temp_remainder) < 0) {
        // 检查是否会溢出
        if (temp_divisor->data[temp_divisor->size - 1] & 0x80000000) {
            break;
        }
        bn_lshift1(temp_divisor);
        shift++;
    }
    
    // 如果左移后超过了被除数，右移一位
    if (bn_cmp(temp_divisor, temp_remainder) > 0) {
        bn_rshift1(temp_divisor);
        shift--;
    }
    
    // 逐位计算商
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

// 模除法 quotient = a / mod, remainder = a % mod
int bn_mod_div(BigNum* quotient, BigNum* remainder, const BigNum* a, const BigNum* mod) {
    return bn_div(quotient, remainder, a, mod);
}

// 模加法 result = (a + b) mod mod
int bn_mod_add(BigNum* result, const BigNum* a, const BigNum* b, const BigNum* mod) {
    if (!result || !a || ! b || !mod) return -1;
    
    uint64_t carry = 0;
    size_t max_size = a->size > b->size ? a->size : b->size;
    max_size = max_size > mod->size ? max_size : mod->size;
    
    BigNum* temp = bn_create(max_size + 1);
    if (!temp) return -1;
    
    // 计算 a + b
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
    
    // 如果结果 >= mod，则减去 mod
    if (bn_cmp(temp, mod) >= 0) {
        bn_sub(result, temp, mod);
    } else {
        bn_copy(result, temp);
    }
    
    bn_destroy(temp);
    return 0;
}

// 模减法 result = (a - b) mod mod
int bn_mod_sub(BigNum* result, const BigNum* a, const BigNum* b, const BigNum* mod) {
    if (! result || !a || !b || !mod) return -1;
    
    // 创建临时变量存储 b mod mod 和 a mod mod
    BigNum* b_mod = bn_create(mod->size);
    BigNum* a_mod = bn_create(mod->size);
    BigNum* temp = bn_create(mod->size + 1);
    
    if (!b_mod || !a_mod || !temp) {
        bn_destroy(b_mod);
        bn_destroy(a_mod);
        bn_destroy(temp);
        return -1;
    }
    
    // 1. 先取模：b_mod = b mod mod
    bn_div(NULL, b_mod, b, mod);
    
    // 2.  先取模：a_mod = a mod mod
    bn_div(NULL, a_mod, a, mod);
    
    // 3. 计算 (mod - b_mod)
    bn_sub(temp, mod, b_mod);
    // 4. 计算 ((mod - b_mod) + a_mod) mod mod
    bn_mod_add(result, temp, a_mod, mod);
    
    bn_destroy(b_mod);
    bn_destroy(a_mod);
    bn_destroy(temp);
    
    return 0;
}
// 模乘法 result = (a * b) mod mod
int bn_mod_mul(BigNum* result, const BigNum* a, const BigNum* b, const BigNum* mod) {
    if (!result || !a || ! b || !mod) return -1;
    
    // 创建足够大的临时变量来存储乘法结果
    size_t temp_size = a->size + b->size + 1;
    BigNum* temp = bn_create(temp_size);
    if (!temp) return -1;
    
    bn_set_zero(temp);
    
    // 长乘法
    for (size_t i = 0; i < a->size; i++) {
        if (a->data[i] == 0) continue;  // 优化：跳过零
        
        uint64_t carry = 0;
        for (size_t j = 0; j < b->size; j++) {
            size_t idx = i + j;
            if (idx >= temp->size) break;
            
            uint64_t prod = (uint64_t)a->data[i] * (uint64_t)b->data[j];
            uint64_t sum = (uint64_t)temp->data[idx] + prod + carry;
            
            temp->data[idx] = (uint32_t)sum;
            carry = sum >> 32;
        }
        
        // 处理最后的进位
        size_t idx = i + b->size;
        if (idx < temp->size && carry > 0) {
            uint64_t sum = (uint64_t)temp->data[idx] + carry;
            temp->data[idx] = (uint32_t)sum;
            carry = sum >> 32;
            
            // 继续传播进位
            idx++;
            while (carry > 0 && idx < temp->size) {
                sum = (uint64_t)temp->data[idx] + carry;
                temp->data[idx] = (uint32_t)sum;
                carry = sum >> 32;
                idx++;
            }
        }
    }
    
    // 取模 - 使用足够大的余数缓冲区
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

// 模逆元 result = a^(-1) mod mod (使用扩展欧几里得算法)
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
        // 计算 quotient = r / newr
        bn_div(quotient, remainder, r, newr);
        
        // 更新 t 和 newt: temp = t - quotient * newt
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
        
        // 更新 r 和 newr
        BigNum* old_r = bn_create(mod->size + 1);
        bn_copy(old_r, r);
        bn_copy(r, newr);
        bn_copy(newr, remainder);
        bn_destroy(old_r);
    }
    
    // 如果 r > 1，则不存在逆元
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
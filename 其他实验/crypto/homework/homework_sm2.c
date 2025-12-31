#include <stdio.h>
#include <windows.h>
#include "bn.h"

#define SM2_ORDER "FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFF7203DF6B21C6052B53BBF40939D54123"

static const char *user1_sig1_r = "1260185C3D7437E6A63F1E18FD810A314A5E27D67884A83F1283D72F1009F699";
static const char *user1_sig1_s = "0E9F423B578A8707C83C1A0A3982F52D0FF718C2B481966E4D839CD566EE7209";
static const char *user1_sig2_r = "1ABAB698181BF3B65DA2C2C0AA1D53ECE519609BFAA9D75C18277CDB5C794B49";
static const char *user1_sig2_s = "EBB541CA42C5CCA5FA1324DDC32D3F352546FE4EECE8034E1D64A2848E2A93B9";

static const char *user2_sig1_r = "CC69FE61FA6F031692A3814E60A61974E3EC16A970717DE4741F95F84409476F";
static const char *user2_sig1_s = "2F761BCEC56F6247F91D5420914717AE63076F1AFFB650AFC13992787DEF67F0";
static const char *user2_sig2_r = "4EF768231B93724E949988E0E8ABABB4F443E26F331793E42BA3CA0D2BB49A81";
static const char *user2_sig2_s = "3E7C938113A188DA73863F9DC16479426D3B447BFB2D4FECEAAB4A3CBA66DA94";

int attack_reused_nonce(const char* sig1_r, const char* sig1_s,
                        const char* sig2_r, const char* sig2_s,
                        const char* curve_order,
                        BigNum** priv_key, BigNum** nonce) {
    BigNum* order = bn_create(8);
    BigNum* r_val1 = bn_create(8);  
    BigNum* s_val1 = bn_create(8);
    BigNum* r_val2 = bn_create(8);
    BigNum* s_val2 = bn_create(8);
    
    BigNum* delta_s = bn_create(8);
    BigNum* delta_r = bn_create(8);
    BigNum* divisor = bn_create(8);
    BigNum* inv_divisor = bn_create(8);
    BigNum* private_d = bn_create(8);
    BigNum* random_k = bn_create(8);
    BigNum* tmp = bn_create(8);
    BigNum* d_plus_one = bn_create(8);
    
    bn_from_hex(order, curve_order);
    bn_from_hex(r_val1, sig1_r);
    bn_from_hex(s_val1, sig1_s);
    bn_from_hex(r_val2, sig2_r);
    bn_from_hex(s_val2, sig2_s);
    

    bn_mod_sub(delta_s, s_val1, s_val2, order);

    bn_mod_sub(delta_r, r_val2, r_val1, order);
    
    bn_mod_sub(divisor, delta_r, delta_s, order);
    
    
    if (mod_inverse(inv_divisor, divisor, order) != 0) {
        printf("Error: inverse calculation failed\n");
        goto cleanup;
    }
    
    bn_mod_mul(private_d, delta_s, inv_divisor, order);
    
    bn_set_one(tmp);
    bn_mod_add(d_plus_one, tmp, private_d, order);
    
    bn_mod_mul(tmp, s_val1, d_plus_one, order);
    
    BigNum* term1 = bn_create(8);
    bn_mod_mul(term1, r_val1, private_d, order);
    
    bn_mod_add(random_k, tmp, term1, order);
    
    BigNum* check1 = bn_create(8);
    bn_mod_sub(check1, random_k, term1, order);
    
    printf("Signature 1 check:\n");
    printf("  s1(1+d) = ");
    bn_print_hex(tmp);
    printf("\n");
    printf("  k - r1*d = ");
    bn_print_hex(check1);
    printf("\n");
    if (bn_cmp(tmp, check1) == 0) {
        printf("  ✓ Pass\n");
    } else {
        printf("  ✗ Fail\n");
    }
    
    BigNum* lhs2 = bn_create(8);
    BigNum* term2 = bn_create(8);
    BigNum* check2 = bn_create(8);
    
    bn_mod_mul(lhs2, s_val2, d_plus_one, order);
    bn_mod_mul(term2, r_val2, private_d, order);
    bn_mod_sub(check2, random_k, term2, order);
    
    printf("Signature 2 check:\n");
    printf("  s2(1+d) = ");
    bn_print_hex(lhs2);
    printf("\n");
    printf("  k - r2*d = ");
    bn_print_hex(check2);
    printf("\n");
    if (bn_cmp(lhs2, check2) == 0) {
        printf("  ✓ Pass\n");
    } else {
        printf("  ✗ Fail\n");
    }
    
    *priv_key = bn_create(8);
    *nonce = bn_create(8);
    bn_copy(*priv_key, private_d);
    bn_copy(*nonce, random_k);
    
    bn_destroy(term2);
    bn_destroy(lhs2);
    bn_destroy(check2);
    bn_destroy(check1);
    bn_destroy(term1);
    
cleanup:
    bn_destroy(order);
    bn_destroy(r_val1);
    bn_destroy(s_val1);
    bn_destroy(r_val2);
    bn_destroy(s_val2);
    bn_destroy(delta_s);
    bn_destroy(delta_r);
    bn_destroy(divisor);
    bn_destroy(inv_divisor);
    bn_destroy(private_d);
    bn_destroy(random_k);
    bn_destroy(tmp);
    bn_destroy(d_plus_one);
    
    return 0;
}


int main() {
    SetConsoleOutputCP(65001);
    
    printf("==========================================================\n");
    printf("SM2 Nonce Reuse Attack Demo\n");
    printf("==========================================================\n\n");
    
    BigNum* d1 = NULL;
    BigNum* k1 = NULL;
    BigNum* d2 = NULL;
    BigNum* k2 = NULL;
    
    printf("User 1 Analysis:\n");
    printf("Signature pair:\n");
    printf("  (r1, s1) = (%s, %s)\n", user1_sig1_r, user1_sig1_s);
    printf("  (r2, s2) = (%s, %s)\n\n", user1_sig2_r, user1_sig2_s);
    
    attack_reused_nonce(user1_sig1_r, user1_sig1_s, user1_sig2_r, user1_sig2_s, 
                        SM2_ORDER, &d1, &k1);
    
    printf("\nRecovered private key d1 = ");
    bn_print_hex(d1);
    printf("\n");
    printf("Recovered nonce k1 = ");
    bn_print_hex(k1);
    printf("\n");
    
    printf("\n==========================================================\n\n");
    
    printf("User 2 Analysis:\n");
    printf("Signature pair:\n");
    printf("  (r1, s1) = (%s, %s)\n", user2_sig1_r, user2_sig1_s);
    printf("  (r2, s2) = (%s, %s)\n\n", user2_sig2_r, user2_sig2_s);
    
    attack_reused_nonce(user2_sig1_r, user2_sig1_s, user2_sig2_r, user2_sig2_s, 
                        SM2_ORDER, &d2, &k2);
    
    printf("\nRecovered private key d2 = ");
    bn_print_hex(d2);
    printf("\n");
    printf("Recovered nonce k2 = ");
    bn_print_hex(k2);
    printf("\n");
    
    if (d1) bn_destroy(d1);
    if (k1) bn_destroy(k1);
    if (d2) bn_destroy(d2);
    if (k2) bn_destroy(k2);
    
    return 0;
}

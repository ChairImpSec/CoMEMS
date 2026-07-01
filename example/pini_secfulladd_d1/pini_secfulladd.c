#include <stdint.h>

void PINI_SECFULLADD(uint32_t x[2], uint32_t y[2], uint32_t z[2], uint32_t w[2]){
    uint32_t a[2];
    uint32_t xor_res[2];
    uint32_t pini_and_res[2];
    
    PINI_XOR(x, y, a);
    PINI_XOR(z, a, w);
    PINI_XOR(x, z, xor_res);
    PINI_AND(a, xor_res, pini_and_res);
    
    w[0] = w[0] ^ ((x[0] ^ pini_and_res[0]) << 1);
    w[1] = w[1] ^ ((x[1] ^ pini_and_res[1]) << 1);
}
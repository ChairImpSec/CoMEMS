#include <stdint.h>

void PINI_XNOR(uint32_t x[2], uint32_t y[2], uint32_t z[2]){
    for(uint32_t i = 0; i < 2; ++i){
        z[i] = x[i] ^ y[i];
    }
    z[1] ^= 0xffffffff;
}
#include <stdint.h>

void PINI_XNOR(uint32_t x[4], uint32_t y[4], uint32_t z[4]){
    for(uint32_t i = 0; i < 4; ++i){
        z[i] = x[i] ^ y[i];
    }
    z[1] ^= 0xffffffff;
}
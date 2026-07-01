#include <stdint.h>

void PINI_XNOR(uint32_t x[3], uint32_t y[3], uint32_t z[3]){
    for(uint32_t i = 0; i < 3; ++i){
        z[i] = x[i] ^ y[i];
    }
    z[1] ^= 0xffffffff;
}
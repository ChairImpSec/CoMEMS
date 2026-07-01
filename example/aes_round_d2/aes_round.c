#include <stdint.h>

void aes_round(uint32_t x[16][3], uint32_t k[16]){
    keyadd(x, k);
    for(uint32_t i = 0; i < 16; ++i)
    {
        sbox(x[i]);
    }
    shiftrows(x);
    mixcolumns(x);
}
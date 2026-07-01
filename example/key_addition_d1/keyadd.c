#include <stdint.h>

void keyadd(uint32_t x[16][2], uint32_t k[16]){
    for(uint32_t i = 0; i < 16; ++i){
        x[i][0] = x[i][0] ^ k[i];
    }
}
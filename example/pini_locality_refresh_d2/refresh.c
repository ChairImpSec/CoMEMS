#include <stdint.h>
#include <stdlib.h>

void REFRESH(uint32_t a[3], uint32_t b[3]){
    b[2] = a[2];
    uint32_t s;
    for(uint32_t i = 0; i < 2; ++i){
        getRandomness(&s);
        b[i] = s;
        b[2] = b[2] ^ (a[i] ^ s);
    }
}

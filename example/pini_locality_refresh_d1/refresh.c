#include <stdint.h>
#include <stdlib.h>

void REFRESH(uint32_t a[2], uint32_t b[2]){
    b[1] = a[1];
    uint32_t s;
    for(uint32_t i = 0; i < 1; ++i){
        getRandomness(&s);
        b[i] = s;
        b[1] = b[1] ^ (a[i] ^ s);
    }
}

#include <stdint.h>
#include <stdlib.h>

void REFRESH(uint32_t a[4], uint32_t b[4]){
    b[3] = a[3];
    uint32_t s;
    for(uint32_t i = 0; i < 3; ++i){
        getRandomness(&s);
        b[i] = s;
        b[3] = b[3] ^ (a[i] ^ s);
    }
}

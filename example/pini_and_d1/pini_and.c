#include <stdint.h>
#include <stdlib.h>

void PINI_AND(uint32_t a[2], uint32_t b[2], uint32_t c[2]){
    uint32_t r[2][2];
    for(uint32_t i = 0; i < 2; ++i){
        for(uint32_t j = i + 1; j < 2; ++j){
            getRandomness(&r[i][j]);
            r[j][i] = r[i][j];
        }
    }    

    uint32_t z[2][2];    
    for(uint32_t k = 0; k < 2; ++k){
        for(uint32_t l = 0; l < 2; ++l){
            if(k != l){
                uint32_t s = b[l] ^ r[k][l];       
                uint32_t p0 = (a[k] ^ 0xffffffff) & r[k][l];
                uint32_t p1 = (a[k] & s);          
                z[k][l] = p0 ^ p1;
            }
        }
    }
    
    c[0] = (a[0] & b[0]) ^ z[0][1];
    c[1] = (a[1] & b[1]) ^ z[1][0];
}
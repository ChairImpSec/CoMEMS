#include <stdint.h>
#include <stdlib.h>

void PINI_AND(uint32_t a[3], uint32_t b[3], uint32_t c[3]){
    uint32_t r[3][3];
    for(uint32_t i = 0; i < 3; ++i){
        for(uint32_t j = i + 1; j < 3; ++j){
            getRandomness(&r[i][j]);
            r[j][i] = r[i][j];
        }
    }    

    uint32_t z[3][3];    
    for(uint32_t k = 0; k < 3; ++k){
        for(uint32_t l = 0; l < 3; ++l){
            if(k != l){
                uint32_t s = b[l] ^ r[k][l];       
                uint32_t p0 = (a[k] ^ 0xffffffff) & r[k][l];
                uint32_t p1 = (a[k] & s);          
                z[k][l] = p0 ^ p1;
            }
        }
    }
    
    c[0] = (a[0] & b[0]) ^ z[0][1] ^ z[0][2];
    c[1] = (a[1] & b[1]) ^ z[1][0] ^ z[1][2];
    c[2] = (a[2] & b[2]) ^ z[2][0] ^ z[2][1];
}
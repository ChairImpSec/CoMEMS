#include <stdint.h>
#include <stdlib.h>

void PINI_AND(uint32_t a[4], uint32_t b[4], uint32_t c[4]){
    uint32_t r[4][4];
    for(uint32_t i = 0; i < 4; ++i){
        for(uint32_t j = i + 1; j < 4; ++j){
            getRandomness(&r[i][j]);
            r[j][i] = r[i][j];
        }
    }    

    uint32_t z[4][4];    
    for(uint32_t k = 0; k < 4; ++k){
        for(uint32_t l = 0; l < 4; ++l){
            if(k != l){
                uint32_t s = b[l] ^ r[k][l];       
                uint32_t p0 = (a[k] ^ 0xffffffff) & r[k][l];
                uint32_t p1 = (a[k] & s);          
                z[k][l] = p0 ^ p1;
            }
        }
    }
    
    c[0] = (a[0] & b[0]) ^ z[0][1] ^ z[0][2] ^ z[0][3];
    c[1] = (a[1] & b[1]) ^ z[1][0] ^ z[1][2] ^ z[1][3];
    c[2] = (a[2] & b[2]) ^ z[2][0] ^ z[2][1] ^ z[2][3];
    c[3] = (a[3] & b[3]) ^ z[3][0] ^ z[3][1] ^ z[3][2];
}
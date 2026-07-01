#include <stdint.h>

void PINI_AND(uint32_t a[2], uint32_t b[2], uint32_t c[2]){
    uint32_t r[2][2];
    for(uint32_t i = 0; i < 2; ++i){
        for(uint32_t j = i + 1; j < 2; ++j){
            getRandomnessByte(&r[i][j]);
            r[j][i] = r[i][j];
        }
    }    

    uint32_t z[2][2];    
    for(uint32_t k = 0; k < 2; ++k){
        for(uint32_t l = 0; l < 2; ++l){
            if(k != l){
                uint32_t p0, p1;
                uint32_t s = b[l] ^ r[k][l];  
                uint32_t tmp =  (a[k] ^ 0xffffffff);     
                gfmult(&tmp, &r[k][l], &p0);
                gfmult(&a[k], &s, &p1);    
                z[k][l] = p0 ^ p1;
            }
        }
    }
    
    gfmult(&a[0], &b[0], &c[0]);
    c[0] = c[0] ^ z[0][1];
    gfmult(&a[1], &b[1], &c[1]);
    c[1] = c[1] ^ z[1][0];
}
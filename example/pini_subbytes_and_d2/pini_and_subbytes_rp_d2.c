#include <stdint.h>

void PINI_AND(uint32_t a[3], uint32_t b[3], uint32_t c[3]){
    uint32_t r[3][3];
    for(uint32_t i = 0; i < 3; ++i){
        for(uint32_t j = i + 1; j < 3; ++j){
            getRandomnessByte(&r[i][j]);
            r[j][i] = r[i][j];
        }
    }    

    uint32_t z[3][3];    
    for(uint32_t k = 0; k < 3; ++k){
        for(uint32_t l = 0; l < 3; ++l){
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
    c[0] = c[0] ^ z[0][1] ^ z[0][2];
    gfmult(&a[1], &b[1], &c[1]);
    c[1] = c[1] ^ z[1][0] ^ z[1][2];
    gfmult(&a[2], &b[2], &c[2]);
    c[2] = c[2] ^ z[2][0] ^ z[2][1];
}
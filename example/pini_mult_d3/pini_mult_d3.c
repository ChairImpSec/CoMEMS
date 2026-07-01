#include <stdint.h>
#define N_SHARES 4

void pini_multiplication(uint32_t x[N_SHARES], uint32_t y[N_SHARES], uint32_t z[N_SHARES]){
    uint32_t r[N_SHARES][N_SHARES];
    for(uint8_t i = 0; i < N_SHARES; ++i){
        for(uint8_t j = i + 1; j < N_SHARES; ++j){
            getRandomness(&r[i][j]);
            r[j][i] = -r[i][j];
        }
    }
    
    uint32_t c[N_SHARES][N_SHARES];    
    for(uint8_t k = 0; k < N_SHARES; ++k){
        for(uint8_t l = 0; l < N_SHARES; ++l){
            if(l != k){
                uint32_t s = y[l] - r[k][l];       
                uint32_t p0 = (x[k] + 0x1) * r[k][l];
                uint32_t p1 = (x[k] * s);          
                c[k][l] = p0 + p1;
            }
        }
    }
    z[0] = (x[0] * y[0]) + c[0][1] + c[0][2] + c[0][3];
    z[1] = (x[1] * y[1]) + c[1][0] + c[1][2] + c[1][3];
    z[2] = (x[2] * y[2]) + c[2][0] + c[2][1] + c[2][3];
    z[3] = (x[3] * y[3]) + c[3][0] + c[3][1] + c[3][2];
}
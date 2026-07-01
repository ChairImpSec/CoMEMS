#include <stdint.h>

void shiftrows(uint32_t x[16][3]){
    for(uint32_t i = 0; i < 3; ++i)
    {
        uint32_t tmp;
        tmp = x[1][i];
        x[1][i] = x[5][i];
        x[5][i] = x[9][i];
        x[9][i] = x[13][i];
        x[13][i] = tmp;

        tmp = x[2][i];
        x[2][i] = x[10][i];
        x[10][i] = tmp;
        tmp = x[6][i];
        x[6][i] = x[14][i];
        x[14][i] = tmp;

        tmp = x[15][i];
        x[15][i] = x[11][i];
        x[11][i] = x[7][i];
        x[7][i] = x[3][i];
        x[3][i] = tmp;
    }
}
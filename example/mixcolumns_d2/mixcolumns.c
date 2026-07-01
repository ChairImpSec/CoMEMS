#include <stdint.h>

void mixcolumns(uint32_t x[16][3]){

    for(uint32_t i = 0; i < 3; ++i)
    {
        for (uint32_t c = 0; c < 4; c++) {
            uint32_t a0 = x[c * 4][i];
            uint32_t a1 = x[c * 4 + 1][i];
            uint32_t a2 = x[c * 4 + 2][i];
            uint32_t a3 = x[c * 4 + 3][i];
            uint32_t b0 = ((a0 << 1) ^ (((a0 >> 7) & 1) * 0x1b)) & 0xff;
            uint32_t b1 = ((a1 << 1) ^ (((a1 >> 7) & 1) * 0x1b)) & 0xff;
            uint32_t b2 = ((a2 << 1) ^ (((a2 >> 7) & 1) * 0x1b)) & 0xff;
            uint32_t b3 = ((a3 << 1) ^ (((a3 >> 7) & 1) * 0x1b)) & 0xff;


            x[c * 4][i]     = b0 ^ b1 ^ a1 ^ a2 ^ a3;
            x[c * 4 + 1][i]  = a0 ^ b1 ^ b2 ^ a2 ^ a3;
            x[c * 4 + 2][i]  = a0 ^ a1 ^ b2 ^ b3 ^ a3;
            x[c * 4 + 3][i]  = b0 ^ a0 ^ a1 ^ a2 ^ b3;
        }
    }

}
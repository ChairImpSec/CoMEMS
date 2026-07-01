#include <stdint.h>

void gfmult(uint32_t *a, uint32_t *b, uint32_t* c) {
    uint8_t r;
    uint8_t tmp_b = *b;
    uint8_t tmp_a = *a;
    r = ((-(tmp_b>>7    )) & tmp_a);
    r = (-(tmp_b>>6 & 1) & tmp_a) ^ (-(r>>7) & 0x1B) ^ (r+r);
    r = (-(tmp_b>>5 & 1) & tmp_a) ^ (-(r>>7) & 0x1B) ^ (r+r);
    r = (-(tmp_b>>4 & 1) & tmp_a) ^ (-(r>>7) & 0x1B) ^ (r+r);
    r = (-(tmp_b>>3 & 1) & tmp_a) ^ (-(r>>7) & 0x1B) ^ (r+r);
    r = (-(tmp_b>>2 & 1) & tmp_a) ^ (-(r>>7) & 0x1B) ^ (r+r);
    r = (-(tmp_b>>1 & 1) & tmp_a) ^ (-(r>>7) & 0x1B) ^ (r+r);
    r = (-(tmp_b    & 1) & tmp_a) ^ (-(r>>7) & 0x1B) ^ (r+r);
    *c = r;
}
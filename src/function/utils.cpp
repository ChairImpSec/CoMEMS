#include "../../inc/function/utils.hpp"

uint32_t get_fresh_virtual_register_number()
{
    static uint32_t virtual_register_number = 128;
    uint32_t fresh_register_number = virtual_register_number;
    virtual_register_number += 1;
    return fresh_register_number;
}

uint32_t get_fresh_randomness()
{
    static uint32_t randomness = 0;
    uint32_t fresh_randomness = randomness;
    randomness += 1;
    return fresh_randomness;
}

bool is_power_of_two(uint32_t x) 
{
    return x != 0 && (x & (x - 1)) == 0;
}
#ifndef FUNCTION_UTILS_HPP
#define FUNCTION_UTILS_HPP

#include <stdint.h>

uint32_t get_fresh_virtual_register_number();
uint32_t get_fresh_randomness();
bool is_power_of_two(uint32_t x);
#endif
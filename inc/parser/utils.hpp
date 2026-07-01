#ifndef PARSER_UTILS_HPP
#define PARSER_UTILS_HPP

#include <string>
#include <fstream>
#include <vector>
#include <stdint.h>
#include "boost/regex.hpp"
#include "boost/algorithm/string/regex.hpp"

std::ifstream get_file(std::string file_path);
std::string get_file_data(std::ifstream& file);
std::string get_substring_between(const std::string& s, const std::string& lhs, const std::string& rhs);
std::string get_last_substring_between(const std::string& s, const std::string& lhs, const std::string& rhs);
std::string get_longest_substring_between(const std::string& s, const std::string& lhs, const std::string& rhs);
std::vector<std::string> split_gimple_instruction(const std::string& s);
uint32_t get_single_array_dimension(const std::string& string_dimension);
std::vector<uint32_t> get_multiple_array_dimensions(const std::string& string_dimensions);
std::vector<std::string> get_multiple_string_array_dimensions(const std::string& string_dimensions);
std::string get_string_dimensions(const std::string& s);
std::vector<std::vector<uint32_t>> get_all_combinations_of_array_dimensions(const std::vector<uint32_t>& dimensions);

bool gimple_variable_is_virtual(const std::string& variable);
bool gimple_variable_is_constant(const std::string& expr);
bool gimple_variable_is_real(const std::string& variable);
bool gimple_variable_is_array(const std::string& expr);
bool gimple_variable_is_pointer(const std::string& expr);
bool gimple_variable_is_address(const std::string& expr);


#endif
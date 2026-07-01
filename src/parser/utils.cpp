#include "../../inc/parser/utils.hpp"
#include <ranges>
#include <algorithm>
#include <iostream>

std::ifstream get_file(std::string file_path)
{
    std::ifstream file(file_path);
    if (!file) 
    {
        throw std::runtime_error("can not open file for path " + file_path + ". Check path or file name");
    }
    return file;
}

std::string get_substring_between(const std::string& s, const std::string& lhs, const std::string& rhs)
{
    return s.substr(s.find(lhs) + 1, s.find(rhs) - s.find(lhs) - 1);
}

std::string get_last_substring_between(const std::string& s, const std::string& lhs, const std::string& rhs)
{
    return s.substr(s.rfind(lhs) + 1, s.rfind(rhs) - s.rfind(lhs) - 1);
}

std::string get_longest_substring_between(const std::string& s, const std::string& lhs, const std::string& rhs)
{
    return s.substr(s.find(lhs) + 1, s.rfind(rhs) - s.find(lhs) - 1);
}

std::vector<std::string> split_gimple_instruction(const std::string& s)
{
    auto view = s | std::views::split(std::string_view{", "})
                     | std::views::transform([](auto&& elems) {
                           return std::string(elems.begin(), elems.end());
                       });

    std::vector<std::string> parts(view.begin(), view.end());
    return parts;
}

std::string get_file_data(std::ifstream& file)
{
    std::string data{std::istreambuf_iterator<char>(file),
                     std::istreambuf_iterator<char>()};
    return data;
}

uint32_t get_single_array_dimension(const std::string& string_dimension)
{
    return std::stoi(string_dimension.substr(string_dimension.find('[') + 1, (string_dimension.find(']') - string_dimension.find('[')) - 1));
}

std::vector<uint32_t> get_multiple_array_dimensions(const std::string& string_dimensions)
{

    std::vector<std::string> separated_string_dimensions = get_multiple_string_array_dimensions(string_dimensions);

    std::vector<uint32_t> dimensions;
    std::ranges::copy(
        separated_string_dimensions | std::views::transform(get_single_array_dimension),
        std::back_inserter(dimensions)
    );

    return dimensions;
}

std::vector<std::string> get_multiple_string_array_dimensions(const std::string& string_dimensions)
{
    // create a view of indices of '['
    auto view = std::views::iota(size_t{0}, string_dimensions.size())
                | std::views::filter([&string_dimensions](size_t i){ return string_dimensions[i] == '['; })
                | std::views::transform([&string_dimensions](size_t i){
                    size_t end = string_dimensions.find(']', i);
                    return string_dimensions.substr(i, end - i + 1);
                });

    std::vector<std::string> separated_string_dimensions;
    std::ranges::copy(view, std::back_inserter(separated_string_dimensions)); // copy elements into vector
    return separated_string_dimensions;
}

std::string get_string_dimensions(const std::string& s)
{
    return s.substr(s.find('['));
}

std::vector<std::vector<uint32_t>> rec_combinations_of_array_dimensions(const std::vector<uint32_t>& dimensions) {
    if (dimensions.empty()) {
        // Base case: one valid "empty" combination
        return std::vector<std::vector<uint32_t>>{std::vector<uint32_t>{}};
    }

    uint32_t curr_dimension = dimensions.at(0);
    std::vector<uint32_t> rest_dims(dimensions.begin() + 1, dimensions.end());
    auto rest_combos = rec_combinations_of_array_dimensions(rest_dims);

    std::vector<std::vector<uint32_t>> result;
    for (uint32_t i = 0; i < curr_dimension; ++i) {
        for (auto const& tail : rest_combos) {
            std::vector<uint32_t> combo;
            combo.reserve(1 + tail.size());
            combo.push_back(i);
            combo.insert(combo.end(), tail.begin(), tail.end());
            result.push_back(std::move(combo));
        }
    }
    return result;
}

std::vector<std::vector<uint32_t>> get_all_combinations_of_array_dimensions(const std::vector<uint32_t>& dimensions)
{
    return rec_combinations_of_array_dimensions(dimensions);
}


bool gimple_variable_is_virtual(const std::string& variable)
{
    return variable.at(0) == '_';
}

bool gimple_variable_is_constant(const std::string& expr)
{
    static const boost::regex decimalRegex(R"(^[+-]?\d+(\.\d+)?$)");
    return boost::regex_match(expr, decimalRegex);
}

bool gimple_variable_is_real(const std::string& variable)
{
    return (!gimple_variable_is_constant(variable)) && (!gimple_variable_is_virtual(variable));
}

bool gimple_variable_is_array(const std::string& expr)
{
    return expr.find("[") != std::string::npos;
}

bool gimple_variable_is_pointer(const std::string& expr)
{
    return expr.find("*") != std::string::npos;
}

bool gimple_variable_is_address(const std::string& expr)
{
    return expr.find("&") != std::string::npos;
}

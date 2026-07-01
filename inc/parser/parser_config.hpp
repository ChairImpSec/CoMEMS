#ifndef PARSER_CONFIG_HPP
#define PARSER_CONFIG_HPP

#include <string>

struct ParserConfig
{
    std::string m_compiler_name;
    std::string m_json_path;
    std::string m_source_file_path;
    std::string m_source_file_name;
};

#endif
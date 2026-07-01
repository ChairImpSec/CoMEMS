#ifndef CLI_CONFIG_HPP
#define CLI_CONFIG_HPP

#include "parser_config.hpp"
#include "sca_config.hpp"
#include "tool_config.hpp"


struct CliConfig
{
    ScaConfig m_sca_config;
    ParserConfig m_parser_config;
    ToolConfig m_tool_config;
};


CliConfig parse_cli(int argc, char* argv[]);

#endif
#include "../../inc/parser/cli_parser.hpp"
#include "../../inc/parser/argparse.hpp"

void add_parser_args(argparse::ArgumentParser& program)
{
    program.add_argument("-p", "--path").help("path to source file.").required();
    program.add_argument("-f", "--file").help("source file.").required();
    program.add_argument("-c", "--compiler").help("compiler to use to generate IR").required();
    program.add_argument("-j", "--json").help("json file to extract initial annotations from").required();
}

void add_tool_args(argparse::ArgumentParser& program)
{
    program.add_argument("-o", "--optimization").nargs(1).default_value(static_cast<uint32_t>(0)).scan<'d', uint32_t>().help("optimization level, defaults to 0");

}

void add_sca_args(argparse::ArgumentParser& program)
{
    program.add_argument("-d", "--dorder").nargs(1).default_value(static_cast<uint32_t>(1)).scan<'d', uint32_t>().help("security order of function, defaults to d=1.");
    auto &group = program.add_mutually_exclusive_group(true);
    group.add_argument("-a").flag().help("function uses arithmetic masking.");
    group.add_argument("-b").flag().help("function uses Boolean masking.");
}

ScaConfig create_sca_config(const argparse::ArgumentParser& program)
{
    ScaConfig config;
    MASKING_TYPE masking_type;

    config.m_order = program.get<uint32_t>("-d");

    if(program.get<bool>("-a"))
    {
        masking_type = MASKING_TYPE::ARITHMETIC;
    }
    
    if(program.get<bool>("-b"))
    {
        masking_type = MASKING_TYPE::BOOLEAN;
    }


    config.m_masking_type = masking_type;

    return config;
}

ParserConfig create_parser_config(const argparse::ArgumentParser& program)
{
    ParserConfig config;
    config.m_compiler_name = program.get<std::string>("-c");
    config.m_source_file_name = program.get<std::string>("-f");
    config.m_json_path = program.get<std::string>("-j");
    config.m_source_file_path = program.get<std::string>("-p");
    return config;
}

ToolConfig create_tool_config(const argparse::ArgumentParser& program)
{
    ToolConfig config;
    config.m_optimizations = program.get<uint32_t>("-o");
    return config;
}


CliConfig parse_cli(int argc, char* argv[])
{
    argparse::ArgumentParser cli_parser("CoMEMS");
    
    add_sca_args(cli_parser);
    add_parser_args(cli_parser);
    add_tool_args(cli_parser);
    
    cli_parser.parse_args(argc, argv);

    ScaConfig sca_config = create_sca_config(cli_parser);
    ParserConfig parser_config = create_parser_config(cli_parser);
    ToolConfig tool_config = create_tool_config(cli_parser);

    return CliConfig{sca_config, parser_config, tool_config};
}

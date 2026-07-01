#ifndef GIMPLE_PARSER_HPP
#define GIMPLE_PARSER_HPP

#include "../function/function_stack.hpp"
#include "parser_config.hpp"
#include <filesystem>
#include "../../inc/annotation_v2/mappings.hpp"
#include <sstream>
#include "json_parser.hpp"
#include "../function/instruction_v2.hpp"

struct GimpleData
{
    std::vector<variant_instruction> instruction;
    FunctionVariables variables;
    Stack stack;
    FunctionData data;
};


GimpleData parse_gimple(const ParserConfig config, const FunctionInputs function_inputs, const FunctionInternalCalls function_calls);

#endif
#ifndef JSON_PARSER_HPP
#define JSON_PARSER_HPP

#include "parser_config.hpp"
#include "../../inc/annotation_v2/mappings.hpp"
#include "../../inc/function/function_subdata_v2.hpp"

struct JsonData
{
    FunctionDescription function_description;
    FunctionInputs function_input;
    FunctionInternalCalls function_calls;
};

JsonData parse_json(const ParserConfig config);

#endif
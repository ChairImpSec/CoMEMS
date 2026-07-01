#include "../inc/parser/cli_parser.hpp"
#include "../inc/parser/json_parser.hpp"
#include "../inc/parser/gimple_parser.hpp"
#include "../inc/function/function_v2.hpp"
#include "../inc/symbolic/handler/ifa_handler.hpp"
#include "../inc/register_allocation/liveness_analysis_v2.hpp"
#include "../inc/symbolic/information_flow_analysis.hpp"
#include "../inc/register_allocation/linear_scan.hpp"
#include "../inc/postprocessing/postprocessing_v2.hpp"
#include <chrono>
#include <iostream>

int main(int argc, char* argv[])
{

    auto start_time = std::chrono::high_resolution_clock::now();

    CliConfig cli_config = parse_cli(argc, argv);
    JsonData json_data = parse_json(cli_config.m_parser_config);
    GimpleData gimple_data = parse_gimple(cli_config.m_parser_config, json_data.function_input, json_data.function_calls);
    FunctionMeta function_meta = FunctionMeta(cli_config.m_sca_config, json_data.function_description, json_data.function_input, json_data.function_calls, gimple_data.variables);
    FunctionContent function_content = FunctionContent(gimple_data.data, gimple_data.stack, gimple_data.instruction);

    Function function = parsing_postprocessing(function_meta, function_content);
    AnnotationTracker annotation_tracker = information_flow_analysis(function);
    LivenessAnalysis analysis = liveness_analysis(function);
    Hints allocation_hints = compute_register_hints(function);
    analysis.m_intervals = assign_fixed_intervals(std::move(analysis.m_intervals), allocation_hints);
    FunctionHints function_hints = compute_function_hints(function);
    analysis.m_intervals = linear_scan_with_holes(analysis.m_intervals, allocation_hints, function_hints, annotation_tracker);

    Function postprocessed_function = postprocessing(std::move(function), analysis);
    postprocessed_function.emit_assembly();
    
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    std::cout << "time taken: " << duration_time.count() << " milliseconds" << std::endl;

    return 0;
}
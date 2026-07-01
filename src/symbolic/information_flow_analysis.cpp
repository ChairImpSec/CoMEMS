#include "../../inc/symbolic/information_flow_analysis.hpp"
#include "../../inc/symbolic/handler/ifa_handler.hpp"

AnnotationTracker information_flow_analysis(const Function& function)
{

    std::vector<variant_instruction> instructions = function.emit_instructions();

    instructions = add_virtual_instructions(std::move(instructions), function.get_meta());
    auto [_, annotation_tracker ] = symbolic_execution(instructions, IfaSymbolicHandler());
    return annotation_tracker;
}

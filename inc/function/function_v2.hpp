#ifndef FUNCTION_V2_HPP
#define FUNCTION_V2_HPP

#include <vector>

#include "instruction_v2.hpp"
#include "function_subdata_v2.hpp"
#include "function_stack.hpp"
#include "../parser/json_parser.hpp"
#include "../parser/gimple_parser.hpp"
#include "../symbolic/handler/poly_handler.hpp"
#include "graph.hpp"
#include "../parser/sca_config.hpp"

//forward declaration for liveness analysis
class LocalLive;
class GlobalLive;
class LivenessInterval;
class Hints;
class FunctionHints;
struct LivenessAnalysis;

struct FunctionContent
{
    explicit FunctionContent(const FunctionData& data, const Stack& stack, const std::vector<variant_instruction>& instructions): m_data(data), m_stack(stack), m_instructions(instructions) {}
    FunctionData m_data;
    Stack m_stack;
    std::vector<variant_instruction> m_instructions;
};

struct FunctionMeta
{
    explicit FunctionMeta(const ScaConfig sca_config,  const FunctionDescription& description, const FunctionInputs& inputs, const FunctionInternalCalls& internal_calls, const FunctionVariables& variables) : m_sca_order(sca_config.m_order), m_masking_type(sca_config.m_masking_type), m_description(description), m_inputs(inputs), m_internal_calls(internal_calls), m_variables(variables) {}
    uint32_t m_sca_order;
    MASKING_TYPE m_masking_type;
    FunctionDescription m_description;
    FunctionInputs m_inputs;
    FunctionInternalCalls m_internal_calls;
    FunctionVariables m_variables;   
};

class Function
{
    public:
        Function(const FunctionMeta& meta, const FunctionContent& content);
        void emit_assembly() const;
        void debug_print() const;
        std::vector<variant_instruction> emit_instructions() const;
        FunctionMeta get_meta() const;
    private:

        FunctionDescription m_description;
        FunctionInputs m_inputs;
        FunctionInternalCalls m_function_internal_calls;
        FunctionVariables m_function_variables;     
        FunctionData m_data;   
        mutable Stack m_stack;
        mutable std::vector<FunctionInstruction> m_instructions;
        mutable Graph m_graph;
        uint32_t m_sca_order;
        MASKING_TYPE m_masking_type;

        friend std::map<uint32_t,LocalLive> compute_local_live_sets(const Function& function);
        friend std::map<uint32_t,GlobalLive> compute_global_live_sets(const Function& function, const std::map<uint32_t,LocalLive>& local_live_sets);
        friend std::vector<LivenessInterval> compute_live_intervals(const Function& function, const std::map<uint32_t,GlobalLive>& global_live_sets);
        friend Hints compute_register_hints(const Function& function);
        friend FunctionHints compute_function_hints(const Function& function);
        friend std::vector<FunctionInstruction> insert_spill(std::vector<FunctionInstruction>&& instructions, const Stack& stack, const std::vector<LivenessInterval>& liveness_intervals);
        friend std::vector<FunctionInstruction> resolve_data_flow(std::vector<FunctionInstruction>&& instructions, const Stack& stack, const Graph& graph, const LivenessAnalysis& analysis);
        friend Function postprocessing(Function&& function, const LivenessAnalysis& analysis);
        friend void insert_trampoline_jumps(Function& function, LivenessAnalysis& analysis);
        friend void sca_postprocessing(Function& function, LivenessAnalysis& analysis);
};

std::vector<variant_instruction> add_virtual_instructions(std::vector<variant_instruction>&& instructions, const FunctionMeta& function_meta);
std::vector<variant_instruction> remove_virtual_instructions(std::vector<variant_instruction>&& instructions);

Function parsing_postprocessing(const FunctionMeta& function_meta, const FunctionContent& function_content);
std::pair<std::vector<variant_instruction>,AnnotationTracker> symbolic_execution(std::vector<variant_instruction> instructions, SymbolicHandler symbolic_handler);


#endif

#ifndef POSTPROCESSING_V2_HPP
#define POSTPROCESSING_V2_HPP

#include <vector>
#include <optional>
#include "../../inc/register_allocation/liveness_analysis_v2.hpp"
#include "../../inc/function/instruction_v2.hpp"

class Function;
class FunctionInstruction;
class LivenessInterval;
class Stack;
class Graph;


struct ResolveData
{
    explicit ResolveData(const LivenessInterval& from_interval, const LivenessInterval& to_interval, const uint32_t from_bb_number, const uint32_t to_bb_number, const uint32_t from_last_id, const uint32_t to_first_id, const bool requires_edge_block) : m_from_interval(from_interval), m_to_interval(to_interval), m_from_bb_number(from_bb_number), m_to_bb_number(to_bb_number), m_from_last_id(from_last_id), m_to_first_id(to_first_id), m_requires_edge_block(requires_edge_block) {}
    LivenessInterval m_from_interval;
    LivenessInterval m_to_interval;
    uint32_t m_from_bb_number;
    uint32_t m_to_bb_number;
    uint32_t m_from_last_id;
    uint32_t m_to_first_id;
    bool m_requires_edge_block;
};

struct EdgeBlock
{
    explicit EdgeBlock(const uint32_t from_bb_number, const uint32_t to_bb_number) : m_from_bb_number(from_bb_number), m_to_bb_number(to_bb_number) {}
    uint32_t m_from_bb_number;
    uint32_t m_to_bb_number;
};

struct ResolveMapping
{
    explicit ResolveMapping(const std::vector<variant_instruction>& instructions, const uint32_t insertion_instruction_id, const std::optional<EdgeBlock> edge_block) : m_instructions(instructions), m_insertion_instruction_id(insertion_instruction_id), m_edge_block(edge_block) {}
    std::vector<variant_instruction> m_instructions;
    uint32_t m_insertion_instruction_id;
    std::optional<EdgeBlock> m_edge_block;
};


Function postprocessing(Function&& function, const LivenessAnalysis& analysis);
std::vector<FunctionInstruction> insert_spill(std::vector<FunctionInstruction>&& instructions, const Stack& stack, const std::vector<LivenessInterval>& liveness_intervals);
std::vector<FunctionInstruction> resolve_data_flow(std::vector<FunctionInstruction>&& instructions, const Stack& stack, const Graph& graph, const LivenessAnalysis& analysis);

#endif
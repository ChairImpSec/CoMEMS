#include "../../inc/function/graph.hpp"
#include <ranges>
#include <iostream>

std::vector<std::vector<bool>> build_adjacency_matrix(const std::vector<variant_instruction>& instructions)
{
    uint32_t num_of_bb = std::count_if(instructions.cbegin(), instructions.cend(), [](const variant_instruction& t){return instruction_is_basic_block_header(t) + FIRST_BB_NUMBER;});

    std::vector<std::vector<bool>> adjacency_matrix(num_of_bb, std::vector<bool>(num_of_bb, false));

    std::vector<std::tuple<variant_instruction, variant_instruction>> header_and_jump_instructions;
    auto view_header_and_jump_instructions = instructions   | std::views::filter([](const auto& t){return instruction_is_basic_block_header(t) || instruction_is_branch_kind(t);}) 
                                                            | std::views::slide(2)
                                                            //remove basic block headers that dont have any jump (e.g. (last) return block)
                                                            | std::views::filter([](const auto& t)
                                                            {
                                                                auto it = t.begin();
                                                                const auto& first  = *it++;
                                                                const auto& second = *it;
                                                                return instruction_is_basic_block_header(first) && instruction_is_branch_kind(second);
                                                            })
                                                            | std::views::transform([](const auto& t)
                                                            {
                                                                auto it = t.begin();
                                                                return std::make_pair(*it, *std::next(it));
                                                            });

    std::ranges::copy(view_header_and_jump_instructions, std::back_inserter(header_and_jump_instructions));
    
    for(const auto& header_and_jump_instruction: header_and_jump_instructions)
    {
        uint32_t bb_number = get_basic_block_header_instruction(std::get<0>(header_and_jump_instruction)).get_label().get_data();
        if(instruction_is_conditional_branch(std::get<1>(header_and_jump_instruction)))
        {
            uint32_t bb_target_number = get_conditional_branch_instruction(std::get<1>(header_and_jump_instruction)).get_label().get_data();
            adjacency_matrix.at(bb_number).at(bb_target_number) = true;
            adjacency_matrix.at(bb_number).at(bb_number + 1) = true; //implicitly the next basic block can be reached as well
        }
        else
        {
            uint32_t bb_target_number = get_unconditional_branch_instruction(std::get<1>(header_and_jump_instruction)).get_label().get_data();
            adjacency_matrix.at(bb_number).at(bb_target_number) = true;
        }

    }

    return adjacency_matrix;

}

std::map<uint32_t, std::vector<uint32_t>> build_predecessors(const std::vector<std::vector<bool>>& adjacency_matrix)
{
    std::map<uint32_t, std::vector<uint32_t>> predecessors;

    for(uint32_t row = 0; row < adjacency_matrix.size(); ++row)
    {
        for(uint32_t column = 0; column < adjacency_matrix.at(row).size(); ++column)
        {
            if(adjacency_matrix.at(row).at(column) == false)
            {
                continue;
            } 
            predecessors[column].emplace_back(row);
        }       
    }

    return predecessors;
}

std::map<uint32_t, std::vector<uint32_t>> build_successors(const std::vector<std::vector<bool>>& adjacency_matrix)
{
    std::map<uint32_t, std::vector<uint32_t>> successors;

    for(uint32_t row = 0; row < adjacency_matrix.size(); ++row)
    {
        for(uint32_t column = 0; column < adjacency_matrix.at(row).size(); ++column)
        {
            if(adjacency_matrix.at(row).at(column) == false)
            {
                continue;
            } 
            successors[row].emplace_back(column);
        }       
    }


    return successors;
}

Graph::Graph(const std::vector<variant_instruction>& instructions)
{
    this->m_adjacency_matrix = build_adjacency_matrix(instructions);
    this->m_predecessors = build_predecessors(this->m_adjacency_matrix);
    this->m_successors = build_successors(this->m_adjacency_matrix);
}


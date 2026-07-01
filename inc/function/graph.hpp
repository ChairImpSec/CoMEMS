#ifndef GRAPH_HPP
#define GRAPH_HPP

#define FIRST_BB_NUMBER 2

#include <map>
#include <vector>
#include <stdint.h>
#include <algorithm>
#include "instruction_v2.hpp"
#include <set>
#include <iostream>
struct Graph
{
    explicit Graph(){};
    Graph(const std::vector<variant_instruction>& instructions);
    uint32_t get_number_of_nodes() const
    {
        return this->m_adjacency_matrix.size();
    }
    std::vector<uint32_t> get_vec_predecessors(uint32_t bb_number) const
    {
        return this->m_predecessors.find(bb_number)->second;
    }
    std::set<uint32_t> get_set_predecessors(uint32_t bb_number) const
    {
        if(!this->m_predecessors.contains(bb_number))
        {
            return std::set<uint32_t>{};
        }

        std::vector<uint32_t> vec_predecessors = this->m_predecessors.find(bb_number)->second;
        return std::set<uint32_t>(vec_predecessors.cbegin(), vec_predecessors.cend());
    }
    std::map<uint32_t, std::vector<uint32_t>> get_successors() const
    {
        return this->m_successors;
    }

    std::vector<uint32_t> get_successors_of(const uint32_t bb_number) const
    {
        if(this->m_successors.contains(bb_number))
        {
            return this->m_successors.at(bb_number);
        }
        return {};
    }
    
    std::vector<std::vector<bool>>                      m_adjacency_matrix;
    std::map<uint32_t, std::vector<uint32_t>>               m_predecessors;   //key: bb number, value: predecessor bb number
    std::map<uint32_t, std::vector<uint32_t>>               m_successors;     //key: bb number, value: successor bb number
};



#endif
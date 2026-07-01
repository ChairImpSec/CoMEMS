#ifndef LOOP_V2_HPP
#define LOOP_V2_HPP

#include <map>
#include <stdint.h>
#include <vector>
#include <set>
#include <unordered_map>
#include "graph.hpp"

struct Dominators
{
    explicit Dominators(const std::map<uint32_t, std::set<uint32_t>>& d) : dominators(d) {};
    bool dominates(const uint32_t n, const uint32_t d) const
    {
        return dominators.find(n)->second.contains(d);
    }
    std::map<uint32_t, std::set<uint32_t>> dominators;
};

struct Loop
{
    explicit Loop(const std::vector<uint32_t>& l) : loop_bb_numbers(l) {};
    uint32_t get_header() const
    {
        return loop_bb_numbers.at(0);
    }
    std::vector<uint32_t> loop_bb_numbers;
};

struct Loops
{
    Loops(const Graph& graph);
    const Dominators dominators;
    const std::vector<Loop> loops;
    //loop father is the smallest enclosing loop
    const std::unordered_map<uint32_t, Loop> loop_fathers; //key: bb_number
    //describes the nesting level, if a loops is outmost, its nesting level is set to 1
    const std::unordered_map<uint32_t, uint32_t> loop_depths; //key: bb_number
};


#endif
#include "../../inc/function/loop_v2.hpp"
#include "../../inc/function/graph.hpp"
#include <ranges>
#include <algorithm>
#include <numeric>
#include <stack>

Dominators compute_dominators(const Graph& graph, uint32_t entry_bb_number = 2);
std::vector<Loop> compute_natural_loops(const Graph& graph, const Dominators& dominators);
bool is_nested(const Loop& inner, const Loop& outer, const Dominators& dominators);
std::unordered_map<uint32_t, Loop> compute_loop_fathers(const std::vector<Loop>& loops, const Dominators& dominators);
bool operator==(const Loop& lhs, const Loop& rhs);

Dominators compute_dominators(const Graph& graph, uint32_t entry_bb_number)
{
    std::map<uint32_t, std::set<uint32_t>> dom;

    std::set<uint32_t> nodes_bb_number(std::ranges::iota_view(0u, graph.get_number_of_nodes()).begin(), std::ranges::iota_view(0u, graph.get_number_of_nodes()).end());

    for(const auto& node_bb_number: nodes_bb_number)
    {
        if(node_bb_number == entry_bb_number)
        {
            dom[node_bb_number].insert(entry_bb_number);
        }
        else
        {
            dom[node_bb_number].insert(nodes_bb_number.begin(), nodes_bb_number.end());
        }
    }

    bool dominators_changed = false;
    do
    {

        dominators_changed = false;

        for(const auto& node_bb_number: nodes_bb_number)
        {
            if(node_bb_number == entry_bb_number)
            {
                continue;
            }
            std::set<uint32_t> new_dom;
            std::set<uint32_t> node_predecessors = graph.get_set_predecessors(node_bb_number);

            if(!node_predecessors.empty())
            {
                new_dom = std::accumulate(std::next(node_predecessors.begin()), node_predecessors.end(), dom.find(*node_predecessors.cbegin())->second, [dom](const std::set<uint32_t>& acc, const uint32_t& pred)
                                                                                                                                                                {
                                                                                                                                                                    std::set<uint32_t> intersection;
                                                                                                                                                                    std::ranges::set_intersection(acc, dom.find(pred)->second, std::inserter(intersection, intersection.end()));
                                                                                                                                                                    return intersection;
                                                                                                                                                                });
            }

            new_dom.insert(node_bb_number);
                                                                                                                                                          

            dominators_changed |= (new_dom != dom[node_bb_number]);
            dom.insert_or_assign(node_bb_number, new_dom);
        }

    }while(dominators_changed);

    return Dominators(dom);

}

std::vector<Loop> compute_natural_loops(const Graph& graph, const Dominators& dominators)
{
    std::vector<Loop> natural_loops;
    for(const auto& [node_bb_number, successor_bb_numbers]: graph.get_successors())
    {
        for(const auto& successor_bb_number: successor_bb_numbers)
        {
            if(!dominators.dominates(node_bb_number, successor_bb_number))
            {
                continue;
            }

            std::vector<uint32_t> loop = {successor_bb_number, node_bb_number};
            std::stack<uint32_t> worklist;
            worklist.push(node_bb_number);

            while(!worklist.empty())
            {
                uint32_t w = worklist.top();
                worklist.pop();
                for(const auto& w_predecessor: graph.get_vec_predecessors(w))
                {
                    if(std::find(loop.cbegin(), loop.cend(), w_predecessor) != loop.cend())
                    {
                        continue;
                    }

                    worklist.push(w_predecessor);

                    if(std::find(loop.cbegin(), loop.cend(), w_predecessor) != loop.cend())
                    {
                        continue;
                    }

                    loop.emplace_back(w_predecessor);

                }
            }

            natural_loops.emplace_back(Loop(loop));

        }
    }
    return natural_loops;
}

bool is_loop_nested(const Loop& inner, const Loop& outer, const Dominators& dominators)
{
    if(!dominators.dominates(inner.get_header(), outer.get_header()))
    {
        return false;
    }

    if(inner == outer)
    {
        return false;
    }

    std::set<uint32_t> set_outer(outer.loop_bb_numbers.begin(), outer.loop_bb_numbers.end());
    return std::ranges::all_of(inner.loop_bb_numbers, [set_outer](const uint32_t& t) { return set_outer.contains(t); });
}



std::unordered_map<uint32_t, Loop> compute_loop_fathers(const std::vector<Loop>& loops, const Dominators& dominators)
{
    std::unordered_map<uint32_t, Loop> loop_fathers;

    for(const auto& loop: loops)
    {
        auto loop_father_view = loops | std::views::filter([loop, dominators](const auto& t){return is_loop_nested(loop, t, dominators);});
        auto it_loop_father = std::ranges::min_element(loop_father_view, {}, [](const auto& t){return t.loop_bb_numbers.size();});
    
        if(it_loop_father == loop_father_view.end())
        {
            continue;
        }

        loop_fathers.insert_or_assign(loop.get_header(), *it_loop_father);
    }

    return loop_fathers;
}

std::unordered_map<uint32_t, uint32_t> compute_loop_depths(const std::vector<Loop> loops, const std::unordered_map<uint32_t, Loop>& loop_fathers)
{
    std::unordered_map<uint32_t, uint32_t> loop_depths;

    for(const auto& loop: loops)
    {
        uint32_t loop_depth = 1;

        Loop tmp = loop;
        while(loop_fathers.find(tmp.get_header()) != loop_fathers.cend())
        {
            loop_depth += 1;
            tmp = loop_fathers.find(tmp.get_header())->second;
        }

        loop_depths.insert_or_assign(loop.get_header(), loop_depth);
    }

    return loop_depths;
}

Loops::Loops(const Graph& graph) : dominators(compute_dominators(graph)), loops(compute_natural_loops(graph, this->dominators)), loop_fathers(compute_loop_fathers(this->loops, this->dominators)), loop_depths(compute_loop_depths(this->loops, this->loop_fathers))
{

}


bool operator==(const Loop& lhs, const Loop& rhs)
{
    return lhs.loop_bb_numbers == rhs.loop_bb_numbers;
}

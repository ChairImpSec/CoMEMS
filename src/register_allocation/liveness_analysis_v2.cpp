#include "../../inc/register_allocation/liveness_analysis_v2.hpp"
#include "../../inc/function/function_v2.hpp"
#include <algorithm>
#include <numeric>
#include <ranges>

std::map<uint32_t, LocalLive> compute_local_live_sets(const Function& function)
{

    struct LiveAcc
    {
        std::map<uint32_t, LocalLive> local_live_map;
        uint32_t current_bb;
    };

    LiveAcc local_live = std::accumulate(function.m_instructions.cbegin(), function.m_instructions.cend(), LiveAcc{}, //two empty local live for empty/reserved  basic blocks 0 and 1
    [](LiveAcc acc, const auto& function_instruction)
    {
        std::visit([&acc](const auto& instr){

            using T = std::decay_t<decltype(instr)>;
            std::vector<variant_operand> operands = instr.get_operands();

            if constexpr (std::is_same_v<T, NilInstruction>) 
            {
            } 
            else if constexpr (std::is_same_v<T, ALUOneSrcInstruction>) 
            {
                if(operand_is_register(operands.at(1)) && (!acc.local_live_map[acc.current_bb].is_in_live_kill(get_register_operand(operands.at(1)).get_data())))
                {
                    acc.local_live_map[acc.current_bb].live_gen_insert(get_register_operand(operands.at(1)).get_data());
                }
                acc.local_live_map[acc.current_bb].live_kill_insert(get_register_operand(operands.at(0)).get_data());
            } 
            else if constexpr (std::is_same_v<T, ALUTwoSrcInstruction>) 
            {
                if(operand_is_register(operands.at(1)) && (!acc.local_live_map[acc.current_bb].is_in_live_kill(get_register_operand(operands.at(1)).get_data())))
                {
                    acc.local_live_map[acc.current_bb].live_gen_insert(get_register_operand(operands.at(1)).get_data());
                }
                if(operand_is_register(operands.at(2)) && (!acc.local_live_map[acc.current_bb].is_in_live_kill(get_register_operand(operands.at(2)).get_data())))
                {
                    acc.local_live_map[acc.current_bb].live_gen_insert(get_register_operand(operands.at(2)).get_data());
                }
                acc.local_live_map[acc.current_bb].live_kill_insert(get_register_operand(operands.at(0)).get_data());
            } 
            else if constexpr (std::is_same_v<T, BasicBlockHeaderInstruction>) 
            {
                acc.current_bb = instr.get_label().get_data();
                acc.local_live_map.insert(std::make_pair(acc.current_bb, LocalLive()));
            } 
            else if constexpr (std::is_same_v<T, BranchExchangeInstruction>)
            {
                if(operand_is_register(operands.at(0)) && (!acc.local_live_map[acc.current_bb].is_in_live_kill(get_register_operand(operands.at(0)).get_data())))
                {
                    acc.local_live_map[acc.current_bb].live_gen_insert(get_register_operand(operands.at(0)).get_data());
                }
            }
            else if constexpr (std::is_same_v<T, CallInstruction>) 
            {
            } 
            else if constexpr (std::is_same_v<T, ConditionalBranchInstruction>) 
            {
                if(operand_is_register(operands.at(0)) && (!acc.local_live_map[acc.current_bb].is_in_live_kill(get_register_operand(operands.at(0)).get_data())))
                {
                    acc.local_live_map[acc.current_bb].live_gen_insert(get_register_operand(operands.at(0)).get_data());
                }
                if(operand_is_register(operands.at(1)) && (!acc.local_live_map[acc.current_bb].is_in_live_kill(get_register_operand(operands.at(1)).get_data())))
                {
                    acc.local_live_map[acc.current_bb].live_gen_insert(get_register_operand(operands.at(1)).get_data());
                }
            } 
            else if constexpr (std::is_same_v<T, LoadInstruction>) 
            {
                if(operand_is_register(operands.at(1)) && (!acc.local_live_map[acc.current_bb].is_in_live_kill(get_register_operand(operands.at(1)).get_data())))
                {
                    acc.local_live_map[acc.current_bb].live_gen_insert(get_register_operand(operands.at(1)).get_data());
                }
                if(operand_is_register(operands.at(2)) && (!acc.local_live_map[acc.current_bb].is_in_live_kill(get_register_operand(operands.at(2)).get_data())))
                {
                    acc.local_live_map[acc.current_bb].live_gen_insert(get_register_operand(operands.at(2)).get_data());
                }
                acc.local_live_map[acc.current_bb].live_kill_insert(get_register_operand(operands.at(0)).get_data());
            } 
            else if constexpr (std::is_same_v<T, LoadDataInstruction>) 
            {
                acc.local_live_map[acc.current_bb].live_kill_insert(get_register_operand(operands.at(0)).get_data());
            } 
            else if constexpr (std::is_same_v<T, ReturnInstruction>) 
            {
            } 
            else if constexpr (std::is_same_v<T, StoreInstruction>) 
            {
                if(operand_is_register(operands.at(0)) && (!acc.local_live_map[acc.current_bb].is_in_live_kill(get_register_operand(operands.at(0)).get_data())))
                {
                    acc.local_live_map[acc.current_bb].live_gen_insert(get_register_operand(operands.at(0)).get_data());
                }
                if(operand_is_register(operands.at(1)) && (!acc.local_live_map[acc.current_bb].is_in_live_kill(get_register_operand(operands.at(1)).get_data())))
                {
                    acc.local_live_map[acc.current_bb].live_gen_insert(get_register_operand(operands.at(1)).get_data());
                }
            } 
            else if constexpr (std::is_same_v<T, UnconditionalJumpInstruction>) 
            {
            } 
            else if constexpr (std::is_same_v<T, VirtualAnnotationInstruction>) 
            {
            } 
            else 
            {
                throw std::logic_error("Invalid variant instruction: ");
            }

        }, function_instruction.m_instruction);

        return acc;

    }
    );

    return local_live.local_live_map;

}

std::map<uint32_t,GlobalLive> compute_global_live_sets(const Function& function, const std::map<uint32_t,LocalLive>& local_live_sets)
{
    auto any_live_set_changed([](const std::map<uint32_t,GlobalLive>& prev, const std::map<uint32_t,GlobalLive>& curr){
        return prev != curr;
    });

    std::map<uint32_t,GlobalLive> curr_global_live_sets;
    std::map<uint32_t,GlobalLive> prev_global_live_sets;

    std::vector<uint32_t> bb_numbers = std::accumulate(function.m_instructions.cbegin(), function.m_instructions.cend(), std::vector<uint32_t>{}, [](std::vector<uint32_t> acc, const auto& function_instruction)
    {
        if(instruction_is_basic_block_header(function_instruction.m_instruction))
        {
            acc.emplace_back(get_basic_block_header_instruction(function_instruction.m_instruction).get_label().get_data());
        }
        return acc;
    });

    std::reverse(bb_numbers.begin(), bb_numbers.end());

    do
    {
        prev_global_live_sets = curr_global_live_sets;

        for (auto const& bb_number: bb_numbers)
        {
            curr_global_live_sets[bb_number].clear_live_out();

            for(uint32_t successor_bb_number: function.m_graph.get_successors_of(bb_number)){
                curr_global_live_sets.at(bb_number).live_out_insert(curr_global_live_sets[successor_bb_number].get_live_in());
            }

            std::set<uint32_t> difference;
            std::set<uint32_t> curr_live_out = curr_global_live_sets.at(bb_number).get_live_out();
            std::set<uint32_t> local_live_kill = local_live_sets.at(bb_number).get_live_kill(); 
            std::set<uint32_t> local_live_gen =  local_live_sets.at(bb_number).get_live_gen(); 

            std::set_difference(curr_live_out.begin(), curr_live_out.end(), local_live_kill.begin(), local_live_kill.end(), std::inserter(difference, difference.end()));
            difference.insert(local_live_gen.begin(), local_live_gen.end());

            curr_global_live_sets.at(bb_number).set_live_in(difference);
        }

    } while (any_live_set_changed(prev_global_live_sets, curr_global_live_sets));
    
    return curr_global_live_sets;

}

std::vector<LivenessInterval> compute_live_intervals([[maybe_unused]]const Function& function, [[maybe_unused]]const std::map<uint32_t,GlobalLive>& global_live_sets)
{



    std::vector<FunctionInstruction>::const_reverse_iterator rit_bb_start = function.m_instructions.crbegin();
    std::vector<FunctionInstruction>::const_reverse_iterator rit_bb_end = std::find_if(function.m_instructions.crbegin(), function.m_instructions.crend(), [](const auto& t){return instruction_is_basic_block_header(t.m_instruction);});

    std::map<uint32_t, std::vector<Range>> register_to_ranges;
    std::map<uint32_t, std::set<uint32_t>> register_to_use_points;
    
    //helper functions to correctly set the ranges
    auto insert_range = [&register_to_ranges](const auto register_number, const auto& range)
    {   
        if(register_to_ranges[register_number].empty())
        {
            register_to_ranges[register_number].emplace_back(range);
        }     
        else if((range.get_to() <= register_to_ranges[register_number].at(0).get_to()) && (range.get_from() >= register_to_ranges[register_number].at(0).get_from())) //range fully contained               
        {
        }
        else if(range.get_to() == register_to_ranges[register_number].at(0).get_from()) //ranges overlap
        {
            register_to_ranges[register_number].at(0).set_from(range.get_from());
        }
        else
        {
            register_to_ranges[register_number].insert(register_to_ranges[register_number].cbegin(), range);
        }
    };

    auto set_first_range = [&register_to_ranges](const auto register_number, const auto instr_id, const auto bb_to_instr_id)
    {

        if(register_to_ranges[register_number].empty())
        {
            register_to_ranges[register_number].emplace_back(Range(instr_id, bb_to_instr_id));
        }
        else
        {
            register_to_ranges[register_number].at(0).set_from(instr_id);
        }
    };  



    while(rit_bb_end != function.m_instructions.crend())
    {

        uint32_t bb_number = get_basic_block_header_instruction(rit_bb_end->m_instruction).get_label().get_data();
        uint32_t bb_from = rit_bb_end->m_instruction_id;
        uint32_t bb_to = rit_bb_start->m_instruction_id + 2;

        for(const auto& reg: global_live_sets.at(bb_number).get_live_out())
        {
            insert_range(reg, Range(bb_from, bb_to));
        }

        while(rit_bb_start != std::next(rit_bb_end))
        {

            std::visit([&register_to_ranges, &register_to_use_points, instruction_id = rit_bb_start->m_instruction_id, bb_from, bb_to, set_first_range, insert_range](const auto& instr){

                using T = std::decay_t<decltype(instr)>;

                std::vector<variant_operand> operands = instr.get_operands();

                if constexpr (std::is_same_v<T, NilInstruction>) 
                {
                } 
                else if constexpr (std::is_same_v<T, ALUOneSrcInstruction>) 
                {
                    if(operand_is_register(operands.at(0)))
                    {
                        uint32_t register_number = get_register_operand(operands.at(0)).get_data();
                        register_to_use_points[register_number].insert(instruction_id);
                        set_first_range(register_number, instruction_id, bb_to);
                    }

                    if(operand_is_register(operands.at(1)))
                    {
                        uint32_t register_number = get_register_operand(operands.at(1)).get_data();
                        register_to_use_points[register_number].insert(instruction_id);
                        insert_range(register_number, Range(bb_from, instruction_id));
                    }
                } 
                else if constexpr (std::is_same_v<T, ALUTwoSrcInstruction>) 
                {
                    if(operand_is_register(operands.at(0)))
                    {
                        uint32_t register_number = get_register_operand(operands.at(0)).get_data();
                        register_to_use_points[register_number].insert(instruction_id);
                        set_first_range(register_number, instruction_id, bb_to);
                    }

                    if(operand_is_register(operands.at(1)))
                    {
                        uint32_t register_number = get_register_operand(operands.at(1)).get_data();
                        register_to_use_points[register_number].insert(instruction_id);
                        insert_range(register_number, Range(bb_from, instruction_id));
                    }

                    if(operand_is_register(operands.at(2)))
                    {
                        uint32_t register_number = get_register_operand(operands.at(2)).get_data();
                        register_to_use_points[register_number].insert(instruction_id);
                        insert_range(register_number, Range(bb_from, instruction_id));
                    }
                } 
                else if constexpr (std::is_same_v<T, BasicBlockHeaderInstruction>) 
                {
                } 
                else if constexpr (std::is_same_v<T, BranchExchangeInstruction>)
                {
                    if(operand_is_register(operands.at(0)))
                    {
                        uint32_t register_number = get_register_operand(operands.at(0)).get_data();
                        register_to_use_points[register_number].insert(instruction_id);
                        insert_range(register_number, Range(bb_from, instruction_id));
                    }
                }
                else if constexpr (std::is_same_v<T, CallInstruction>) 
                {
                    for(const auto& parameter: instr.get_parameters())
                    {
                        if(operand_is_register(parameter))
                        {
                            uint32_t register_number = get_register_operand(parameter).get_data();
                            register_to_use_points[register_number].insert(instruction_id);
                            insert_range(register_number, Range(bb_from, instruction_id));
                        }
                    }
                } 
                else if constexpr (std::is_same_v<T, ConditionalBranchInstruction>) 
                {
                    if(operand_is_register(operands.at(0)))
                    {
                        uint32_t register_number = get_register_operand(operands.at(0)).get_data();
                        register_to_use_points[register_number].insert(instruction_id);
                        insert_range(register_number, Range(bb_from, instruction_id));
                    }

                    if(operand_is_register(operands.at(1)))
                    {
                        uint32_t register_number = get_register_operand(operands.at(1)).get_data();
                        register_to_use_points[register_number].insert(instruction_id);
                        insert_range(register_number, Range(bb_from, instruction_id));
                    }
                } 
                else if constexpr (std::is_same_v<T, LoadInstruction>) 
                {
                    if(operand_is_register(operands.at(0)))
                    {
                        uint32_t register_number = get_register_operand(operands.at(0)).get_data();
                        register_to_use_points[register_number].insert(instruction_id);
                        set_first_range(register_number, instruction_id, bb_to);
                    }

                    if(operand_is_register(operands.at(1)))
                    {
                        uint32_t register_number = get_register_operand(operands.at(1)).get_data();
                        register_to_use_points[register_number].insert(instruction_id);
                        insert_range(register_number, Range(bb_from, instruction_id));
                    }

                    if(operand_is_register(operands.at(2)))
                    {
                        uint32_t register_number = get_register_operand(operands.at(2)).get_data();
                        register_to_use_points[register_number].insert(instruction_id);
                        insert_range(register_number, Range(bb_from, instruction_id));
                    }
                } 
                else if constexpr (std::is_same_v<T, LoadDataInstruction>) 
                {
                    if(operand_is_register(operands.at(0)))
                    {
                        uint32_t register_number = get_register_operand(operands.at(0)).get_data();
                        register_to_use_points[register_number].insert(instruction_id);
                        set_first_range(register_number, instruction_id, bb_to);
                    }
                } 
                else if constexpr (std::is_same_v<T, ReturnInstruction>) 
                {
                } 
                else if constexpr (std::is_same_v<T, StoreInstruction>) 
                {

                    if(operand_is_register(operands.at(0)))
                    {
                        uint32_t register_number = get_register_operand(operands.at(0)).get_data();
                        register_to_use_points[register_number].insert(instruction_id);
                        insert_range(register_number, Range(bb_from, instruction_id));
                    }

                    if(operand_is_register(operands.at(1)))
                    {
                        uint32_t register_number = get_register_operand(operands.at(1)).get_data();
                        register_to_use_points[register_number].insert(instruction_id);
                        insert_range(register_number, Range(bb_from, instruction_id));
                    }
                } 
                else if constexpr (std::is_same_v<T, UnconditionalJumpInstruction>) 
                {
                } 
                else if constexpr (std::is_same_v<T, VirtualAnnotationInstruction>) 
                {
                } 
                else 
                {
                    throw std::logic_error("Invalid variant instruction: ");
                }

            }, rit_bb_start->m_instruction);


            rit_bb_start = std::next(rit_bb_start);
        }


        rit_bb_start = std::next(rit_bb_end);
        rit_bb_end = std::find_if(rit_bb_start, function.m_instructions.crend(), [](const auto& t){return instruction_is_basic_block_header(t.m_instruction);});
    }


    std::set<uint32_t> virtual_registers(std::ranges::begin(std::views::keys(register_to_ranges)), std::ranges::end(std::views::keys(register_to_ranges)));

    std::vector<LivenessInterval> liveness_intervals;
    std::transform(virtual_registers.cbegin(), virtual_registers.cend(), std::back_inserter(liveness_intervals), [register_to_ranges, register_to_use_points](const auto& t){return LivenessInterval(t, register_to_ranges.at(t), register_to_use_points.at(t));});

    return liveness_intervals;

}



LivenessAnalysis liveness_analysis(const Function& function)
{

    std::map<uint32_t,LocalLive> local_live_sets = compute_local_live_sets(function);

    std::map<uint32_t,GlobalLive> global_live_sets = compute_global_live_sets(function, local_live_sets);

    std::vector<LivenessInterval> live_intervals = compute_live_intervals(function, global_live_sets);

    return LivenessAnalysis(local_live_sets, global_live_sets, live_intervals);
}

LivenessAnalysis recompute_liveness_analysis(const Function& function, const std::vector<LivenessInterval>& intervals)
{
    LivenessAnalysis analysis = liveness_analysis(function);
    for(auto& interval: analysis.m_intervals)
    {
        interval = interval.with_hard_register_number(std::find_if(intervals.cbegin(), intervals.cend(), [virtual_register_number = interval.get_virtual_register()](const auto& t){return t.get_virtual_register() == virtual_register_number;})->get_opt_hard_register());
    }

    //sometimes the stack pointer appears and frame pointer only after register allocation, in this case we set it to its hard register here
    auto it_r65_interval = std::find_if(analysis.m_intervals.begin(), analysis.m_intervals.end(), [](const auto& t){return t.get_virtual_register() == VIRTUAL_SP_REGISTER_NUMBER;});
    if((it_r65_interval != analysis.m_intervals.end()) && (it_r65_interval->get_opt_hard_register() == std::nullopt))
    {
        *it_r65_interval = it_r65_interval->with_hard_register_number(7);
    }
    auto it_r66_interval = std::find_if(analysis.m_intervals.begin(), analysis.m_intervals.end(), [](const auto& t){return t.get_virtual_register() == VIRTUAL_R13_REGISTER_NUMBER;});
    if((it_r66_interval != analysis.m_intervals.end()) && (it_r66_interval->get_opt_hard_register() == std::nullopt))
    {
        *it_r66_interval = it_r66_interval->with_hard_register_number(13);
    }
    return analysis;
}


bool operator==(const GlobalLive& lhs, const GlobalLive& rhs)
{
    return (lhs.get_live_in() == rhs.get_live_in()) && (lhs.get_live_out() == rhs.get_live_out());
}

void LocalLive::live_kill_insert(uint32_t k) { this->m_live_kill.insert(k); }
void LocalLive::live_gen_insert(uint32_t g) { this->m_live_gen.insert(g); }
bool LocalLive::is_in_live_kill(uint32_t k) const { return this->m_live_kill.find(k) != this->m_live_kill.end(); }
std::set<uint32_t> LocalLive::get_live_kill() const { return this->m_live_kill; }
std::set<uint32_t> LocalLive::get_live_gen() const { return this->m_live_gen; }

void GlobalLive::live_in_insert(uint32_t i) { this->m_live_in.insert(i); }
void GlobalLive::live_out_insert(uint32_t o) { this->m_live_out.insert(o); }
void GlobalLive::live_out_insert(std::set<uint32_t> o) { this->m_live_out.insert(o.begin(), o.end()); }
void GlobalLive::set_live_in(std::set<uint32_t> i) { this->m_live_in = i; }
void GlobalLive::clear_live_out() { this->m_live_out.clear(); }
std::set<uint32_t> GlobalLive::get_live_in() const { return this->m_live_in; }
std::set<uint32_t> GlobalLive::get_live_out() const { return this->m_live_out; }
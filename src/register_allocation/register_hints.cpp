#include "../../inc/register_allocation/register_hint.hpp"
#include "../../inc/function/function_v2.hpp"
#include <ranges>
#include "../../inc/function/architectural_constraints/Armv6m.hpp"
#include <cassert>
#include "../../inc/function/loop_v2.hpp"


std::vector<LivenessInterval> assign_fixed_intervals(std::vector<LivenessInterval>&& intervals, const Hints& hints)
{
    for(auto& interval: intervals)
    {
        if(hints.is_fixed(interval.get_virtual_register()))
        {
            interval = interval.with_hard_register_number(hints.get_fixed_hard_register_number(interval.get_virtual_register()));
        }
    }

    return std::move(intervals);
}

Hints compute_register_hints(const Function& function)
{
    Hints register_hints;

    //destination registers of func_mov instructions are fixed
    auto func_mov_views = function.m_instructions | std::views::filter([](const auto& t)
                                {
                                    return (instruction_is_aluonesrc_kind(t.m_instruction) && (get_aluonesrc_instruction(t.m_instruction).get_mnemonic() == MNEMONIC::FUNC_MOV)) ||
                                    (instruction_is_call_kind(t.m_instruction));
                                });
    
    uint32_t hard_register = 0;

    for(const auto& func_mov_view : func_mov_views)
    {
        if(instruction_is_call_kind(func_mov_view.m_instruction))
        {
            hard_register = 0;
            continue;
        }
        std::vector<variant_operand> operands = get_aluonesrc_instruction(func_mov_view.m_instruction).get_operands();
        register_hints.only_hint(get_register_operand(operands.at(0)).get_data(), FixedHint(hard_register));
        hard_register += 1;
    }

    //destination registers of plain move instructions would like to get the same hard register as the source, except for instructions that move the stack register
    auto mov_views = function.m_instructions | std::views::filter([](const auto& t)
                                                {
                                                    return (instruction_is_aluonesrc_kind(t.m_instruction) && (get_aluonesrc_instruction(t.m_instruction).get_mnemonic() == MNEMONIC::MOV));
                                                })
                                            | std::views::filter([](const auto& t)
                                                {
                                                    return operand_is_register(get_aluonesrc_instruction(t.m_instruction).get_operands().at(1)) && 
                                                    (get_register_operand(get_aluonesrc_instruction(t.m_instruction).get_operands().at(1)).get_data() != VIRTUAL_SP_REGISTER_NUMBER);
                                                });

    for(const auto& mov_view : mov_views)
    {
        std::vector<variant_operand> operands = get_aluonesrc_instruction(mov_view.m_instruction).get_operands();
        register_hints.add_hint(get_register_operand(operands.at(0)).get_data(), PartnerHint(get_register_operand(operands.at(1)).get_data(), mov_view.m_instruction_id));
    }


    //at this point we have to ensure that the stack pointer and the input arguments get the correct hard register, i.e. they need to be fixed
    register_hints.only_hint(VIRTUAL_SP_REGISTER_NUMBER, InputHint(R7));

    std::vector<size_t> inputs(function.m_inputs.m_names.size());
    std::ranges::iota(inputs, 0);
    for(const auto& input: inputs)
    {
        register_hints.only_hint(VIRTUAL_FIRST_ARGUMENT_REGISTER_NUMBER + input, InputHint(input));
    }

    return register_hints;
}


bool Hints::is_fixed(const uint32_t virtual_register) const
{
    if(this->m_virtual_register_to_hints.find(virtual_register) == this->m_virtual_register_to_hints.end())
    {
        return false;
    }

    return std::holds_alternative<FixedHint>(this->m_virtual_register_to_hints.find(virtual_register)->second.at(0));
}

bool Hints::is_input(const uint32_t virtual_register) const
{
    if(this->m_virtual_register_to_hints.find(virtual_register) == this->m_virtual_register_to_hints.end())
    {
        return false;
    }

    return std::holds_alternative<InputHint>(this->m_virtual_register_to_hints.find(virtual_register)->second.at(0));
}

uint32_t Hints::get_fixed_hard_register_number(const uint32_t virtual_register) const
{
    return std::get<FixedHint>(this->m_virtual_register_to_hints.find(virtual_register)->second.at(0)).get_hard_register();
}

uint32_t Hints::get_input_hard_register_number(const uint32_t virtual_register) const
{
    return std::get<InputHint>(this->m_virtual_register_to_hints.find(virtual_register)->second.at(0)).get_hard_register();
}

uint32_t Hints::get_partner_virtual_register_number_at(const uint32_t virtual_register, const uint32_t instruction_id) const
{
    std::vector<variant_hint> hints = this->m_virtual_register_to_hints.find(virtual_register)->second;
    auto hint = hints | std::views::filter([](const auto& t){ return std::holds_alternative<PartnerHint>(t); })
                              | std::views::filter([instruction_id](const auto& t) {return std::get<PartnerHint>(t).is_instruction_id(instruction_id);});

    assert(hint.begin() != hint.end());

    return std::get<PartnerHint>(*hint.begin()).get_partner_register();
}

void Hints::split(uint32_t virtual_register, uint32_t new_virtual_register, uint32_t split_position)
{
    //first if there is an entry of the virtual register we have to split it
    auto it = std::find_if(this->m_virtual_register_to_hints.begin(), this->m_virtual_register_to_hints.end(), [virtual_register](const auto& t){return t.first == virtual_register;});
    if(it != this->m_virtual_register_to_hints.end())
    {
        std::vector<variant_hint> hints_after_split_position;
        std::copy_if(it->second.cbegin(), it->second.cend(), std::back_inserter(hints_after_split_position), [split_position](const auto& t){ 
                                                                                                                                                if(std::holds_alternative<PartnerHint>(t))
                                                                                                                                                {
                                                                                                                                                    return !std::get<PartnerHint>(t).is_instr_id_smaller_than(split_position);
                                                                                                                                                }
                                                                                                                                                return false;
                                                                                                                                            });
        it->second.erase(std::remove_if(it->second.begin(), it->second.end(), [split_position](const auto& t){
                                                                                                                if(std::holds_alternative<PartnerHint>(t))
                                                                                                                {
                                                                                                                    return !std::get<PartnerHint>(t).is_instr_id_smaller_than(split_position);
                                                                                                                }
                                                                                                                return false;
                                                                                                            }), it->second.end());
    }

    //second rename every partner register that is the virtual register and comes after the split position with the new virtual register
    for(auto& [ _ ,v]: this->m_virtual_register_to_hints)
    {
        auto filtered = v 
        | std::views::filter([](auto& t){return std::holds_alternative<PartnerHint>(t);})
        | std::views::filter([virtual_register](auto& t){return std::get<PartnerHint>(t).get_partner_register() == virtual_register;})
        | std::views::filter([split_position](auto& t){return !std::get<PartnerHint>(t).is_instr_id_smaller_than(split_position);});

        std::ranges::for_each(filtered, [new_virtual_register](auto& t){ t = PartnerHint(new_virtual_register, std::get<PartnerHint>(t).get_instr_id());});
    }

}



bool Hints::has_partner_hint(const uint32_t virtual_register) const
{
    return this->m_virtual_register_to_hints.find(virtual_register) != this->m_virtual_register_to_hints.end();
}


FunctionHints compute_function_hints(const Function& function)
{
    FunctionHints function_hints;
    Loops loops = Loops(function.m_graph);
    for(const auto& instruction: function.m_instructions | std::views::filter([](const auto& t){return instruction_is_basic_block_header(t.m_instruction);}))
    {
        uint32_t bb_number = get_basic_block_header_instruction(instruction.m_instruction).get_label().get_data();
        uint32_t loop_depth = 0;
        if(loops.loop_depths.find(bb_number) != loops.loop_depths.end())
        {
            loop_depth = loops.loop_depths.find(bb_number)->second;
        }
        function_hints.m_bb_header_id_to_loop_depth.insert_or_assign(instruction.m_instruction_id, loop_depth);
    }

    return function_hints;
}
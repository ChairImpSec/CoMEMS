#include "../../inc/postprocessing/postprocessing_v2.hpp"
#include "../../inc/register_allocation/live_interval_v2.hpp"
#include "../../inc/function/function_v2.hpp"
#include "../../inc/function/architectural_constraints/Armv6m.hpp"
#include "../../inc/symbolic/handler/ifa_handler.hpp"
#include "../../inc/annotation_v2/evaluator.hpp"
#include "../../inc/function/utils.hpp"
#include <cassert>
#include <numeric>
#include <cmath>
#include <optional>

Stack assign_split_intervals_stack_position(Stack stack, const std::vector<LivenessInterval>& liveness_intervals);

void sca_postprocessing(Function& function, LivenessAnalysis& analysis);


std::vector<FunctionInstruction> replace_virtual_split_registers(std::vector<FunctionInstruction>&& instructions, const std::vector<LivenessInterval>& intervals);
variant_instruction replace_virtual_split_registers(NilInstruction instruction,                 [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id);
variant_instruction replace_virtual_split_registers(ALUOneSrcInstruction instruction,           [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id);
variant_instruction replace_virtual_split_registers(ALUTwoSrcInstruction instruction,           [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id);
variant_instruction replace_virtual_split_registers(BasicBlockHeaderInstruction instruction,    [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id);
variant_instruction replace_virtual_split_registers(CallInstruction instruction,                [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id);
variant_instruction replace_virtual_split_registers(ConditionalBranchInstruction instruction,   [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id);
variant_instruction replace_virtual_split_registers(LoadInstruction instruction,                [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id);
variant_instruction replace_virtual_split_registers(LoadDataInstruction instruction,            [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id);
variant_instruction replace_virtual_split_registers(ReturnInstruction instruction,              [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id);
variant_instruction replace_virtual_split_registers(StackInstruction instruction,               [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id);
variant_instruction replace_virtual_split_registers(StoreInstruction instruction,               [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id);
variant_instruction replace_virtual_split_registers(BranchExchangeInstruction instruction,      [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id);
variant_instruction replace_virtual_split_registers(UnconditionalJumpInstruction instruction,   [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id);
variant_instruction replace_virtual_split_registers(VirtualAnnotationInstruction instruction,   [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id);

std::vector<FunctionInstruction> replace_virtual_with_physical_registers(std::vector<FunctionInstruction>&& instructions, const std::vector<LivenessInterval>& intervals);
variant_instruction replace_virtual_with_physical_registers(NilInstruction instruction,                 [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register);
variant_instruction replace_virtual_with_physical_registers(ALUOneSrcInstruction instruction,           [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register);
variant_instruction replace_virtual_with_physical_registers(ALUTwoSrcInstruction instruction,           [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register);
variant_instruction replace_virtual_with_physical_registers(BasicBlockHeaderInstruction instruction,    [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register);
variant_instruction replace_virtual_with_physical_registers(CallInstruction instruction,                [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register);
variant_instruction replace_virtual_with_physical_registers(ConditionalBranchInstruction instruction,   [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register);
variant_instruction replace_virtual_with_physical_registers(LoadInstruction instruction,                [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register);
variant_instruction replace_virtual_with_physical_registers(LoadDataInstruction instruction,            [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register);
variant_instruction replace_virtual_with_physical_registers(ReturnInstruction instruction,              [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register);
variant_instruction replace_virtual_with_physical_registers(StackInstruction instruction,               [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register);
variant_instruction replace_virtual_with_physical_registers(StoreInstruction instruction,               [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register);
variant_instruction replace_virtual_with_physical_registers(BranchExchangeInstruction instruction,      [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register);
variant_instruction replace_virtual_with_physical_registers(UnconditionalJumpInstruction instruction,   [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register);
variant_instruction replace_virtual_with_physical_registers(VirtualAnnotationInstruction instruction,   [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register);

std::vector<FunctionInstruction> instruction_cleanup(std::vector<FunctionInstruction>&& instructions);

uint32_t get_highest_bb_number(const std::vector<FunctionInstruction>& instructions);
std::set<uint32_t> collect_used_register_numbers(const std::vector<FunctionInstruction>& instructions);
std::vector<FunctionInstruction> resolve_cyclic_function_moves(std::vector<FunctionInstruction>&& instructions, const std::vector<LivenessInterval>& intervals);
void insert_trampoline_jumps(Function& function, LivenessAnalysis& analysis);
std::vector<FunctionInstruction> prolog(std::vector<FunctionInstruction>&& instructions, const Stack& stack, std::set<uint32_t> used_register_numbers);
std::vector<FunctionInstruction> epilog(std::vector<FunctionInstruction>&& instructions, const Stack& stack, std::set<uint32_t> used_register_numbers);

FunctionVariables update_virtual_split_variables(FunctionVariables&& variables, const std::vector<LivenessInterval>& intervals);

Function postprocessing(Function&& function, const LivenessAnalysis& analysis)
{
    function.m_instructions = replace_virtual_split_registers(std::move(function.m_instructions), analysis.m_intervals);
    function.m_function_variables = update_virtual_split_variables(std::move(function.m_function_variables), analysis.m_intervals);


    //give all spilled intervals a stack position
    function.m_stack = assign_split_intervals_stack_position(function.m_stack, analysis.m_intervals);

    //insert the spill instructions
    function.m_instructions = insert_spill(std::move(function.m_instructions), function.m_stack, analysis.m_intervals);

    //resolve data flow
    function.m_instructions = resolve_data_flow(std::move(function.m_instructions), function.m_stack, function.m_graph, analysis);
    function.m_instructions = align_instruction_ids(std::move(function.m_instructions));
    function.m_graph = Graph(function.emit_instructions());

    LivenessAnalysis updated_analysis = recompute_liveness_analysis(function, analysis.m_intervals);

    //sca postprocessing
    sca_postprocessing(function, updated_analysis);

    function.m_instructions = align_instruction_ids(std::move(function.m_instructions));
    function.m_graph = Graph(function.emit_instructions());
    updated_analysis = recompute_liveness_analysis(function, updated_analysis.m_intervals);

    insert_trampoline_jumps(function, updated_analysis);
    // //prolog + epilog
    std::set<uint32_t> used_virtual_register_numbers = collect_used_register_numbers(function.m_instructions);

    function.m_instructions = prolog(std::move(function.m_instructions), function.m_stack, used_virtual_register_numbers);

    function.m_instructions = epilog(std::move(function.m_instructions), function.m_stack, used_virtual_register_numbers);

    function.m_instructions = replace_virtual_with_physical_registers(std::move(function.m_instructions), updated_analysis.m_intervals);

    //cleanup (remove coalescing moves, remove unconditional fall through)
    function.m_instructions = instruction_cleanup(std::move(function.m_instructions));

    return std::move(function);
}

Stack assign_split_intervals_stack_position(Stack stack, const std::vector<LivenessInterval>& liveness_intervals)
{
    //filter all spilled parent intervals
    auto split_parents_intervals = 
    liveness_intervals 
    | std::views::filter([](const auto& t){return !t.has_parent() && t.has_children();});

    for(const auto& split_parent_interval: split_parents_intervals)
    {
        //collect all children
        std::vector<uint32_t> virtual_registers_with_same_stack_address;
        split_parent_interval.rec_get_split_children(virtual_registers_with_same_stack_address, liveness_intervals);

        stack.update_stack(virtual_registers_with_same_stack_address);
    }
    return stack;
}


//we can avoid emitting a spill move if the corresponding interval does not change the value, i.e. only used as source
bool optimize_spill_store(const std::vector<FunctionInstruction>& instructions, const LivenessInterval& interval)
{


    for(const auto& use_point: interval.get_use_points())
    {
        FunctionInstruction instruction = *std::find_if(instructions.cbegin(), instructions.cend(), [use_point](const auto& t){return t.m_instruction_id == use_point;});

        if(std::visit([virtual_register = interval.get_virtual_register()](const auto& instr){return instr.is_dest(virtual_register);}, instruction.m_instruction))
        {
            return false;
        }
    }

    if((interval.get_start_id() == 0) && (interval.get_virtual_register() < 128))
    {
        return false;
    }

    return true;
}

std::vector<FunctionInstruction> replace_virtual_with_physical_registers(std::vector<FunctionInstruction>&& instructions, [[maybe_unused]]const std::vector<LivenessInterval>& intervals)
{

    std::map<uint32_t, uint32_t> virtual_to_physical_register;
    for(const auto& interval: intervals | std::views::filter([](const auto& t){return t.get_opt_hard_register().has_value();}))
    {
        virtual_to_physical_register.insert_or_assign(interval.get_virtual_register(), interval.get_hard_register());
    }
    //special registers that may not be represented in the intervals
    virtual_to_physical_register.insert_or_assign(VIRTUAL_R13_REGISTER_NUMBER, R13);
    virtual_to_physical_register.insert_or_assign(VIRTUAL_FREE_SPILL_REGISTER, R12);
    virtual_to_physical_register.insert_or_assign(VIRTUAL_SP_REGISTER_NUMBER, R7);


    for(auto& instruction: instructions)
    {
        instruction.m_physical_instruction = std::visit([virtual_to_physical_register](const auto& t){ return replace_virtual_with_physical_registers(t, virtual_to_physical_register);}, instruction.m_instruction);
    }

    return std::move(instructions);
}

std::vector<variant_instruction> create_spill_load(const uint32_t stack_offset, uint32_t virtual_register)
{
    InstructionFactory instruction_factory;
    std::vector<variant_instruction> new_instructions;

    auto get_divisors_power_of_two = [](uint32_t s_o){
        std::vector<uint32_t> divisors = divisors_up_to_imm8(s_o);
        std::sort(divisors.begin(), divisors.end());
        auto divisors_power_of_two_view = divisors | std::views::filter([s_o](const auto& t)
        {
            uint32_t quotient = s_o / t;
            return (quotient > 0) && ((quotient & (quotient - 1)) == 0);
        });
        std::vector<uint32_t> divisors_power_of_two;
        std::ranges::copy(divisors_power_of_two_view, std::back_inserter(divisors_power_of_two));
        return divisors_power_of_two;
    };

    if(stack_offset < ((IMM5-1) << 2))
    {
        variant_instruction instr = instruction_factory.create(MNEMONIC::LOAD, std::vector<variant_operand>{RegisterOperand(virtual_register), RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), ConstOperand(stack_offset)});
        new_instructions.emplace_back(instr);
    }
    else if(stack_offset < IMM8) //TODO: we can actually do (IMM8 - 1) << 2
    {
        new_instructions.emplace_back
        (
            instruction_factory.create(MNEMONIC::LOAD, std::vector<variant_operand>{RegisterOperand(virtual_register), RegisterOperand(VIRTUAL_R13_REGISTER_NUMBER), ConstOperand(stack_offset)})
        );
    }
    else
    {
        //we know that the stack offset is a multiple of 4 and therefore a power of 2
        auto divisors_power_of_two = get_divisors_power_of_two(stack_offset);


        if(!divisors_power_of_two.empty())
        {
            new_instructions.emplace_back
            (
                instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{RegisterOperand(virtual_register), ConstOperand(divisors_power_of_two.back())})
            );
            new_instructions.emplace_back
            (
                instruction_factory.create(MNEMONIC::SHIFT_LEFT, std::vector<variant_operand>{RegisterOperand(virtual_register), RegisterOperand(virtual_register), ConstOperand(log2(stack_offset/divisors_power_of_two.back()))})
            );
        }
        else
        {
            uint32_t add_offset = 4;
            divisors_power_of_two = get_divisors_power_of_two(stack_offset - add_offset);
            while(divisors_power_of_two.empty())
            {
                add_offset += 4;
                divisors_power_of_two = get_divisors_power_of_two(stack_offset - add_offset);
            }
            
            assert(!divisors_power_of_two.empty());
            assert(add_offset < 255);

            new_instructions.emplace_back(
                instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{RegisterOperand(virtual_register), ConstOperand(divisors_power_of_two.back())})
            );
            new_instructions.emplace_back(
                instruction_factory.create(MNEMONIC::SHIFT_LEFT, std::vector<variant_operand>{RegisterOperand(virtual_register), RegisterOperand(virtual_register), ConstOperand(log2((stack_offset-4)/divisors_power_of_two.back()))})
            );
            new_instructions.emplace_back(
                instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{RegisterOperand(virtual_register), RegisterOperand(virtual_register), ConstOperand(add_offset)})
            );
        }

        new_instructions.emplace_back
        (
            instruction_factory.create(MNEMONIC::LOAD, std::vector<variant_operand>{RegisterOperand(virtual_register), RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(virtual_register)})
        );
    }

    return new_instructions;
}

std::vector<variant_instruction> create_spill_store(const uint32_t stack_offset, uint32_t virtual_register)
{
    InstructionFactory instruction_factory;
    std::vector<variant_instruction> new_instructions;

    auto get_divisors_power_of_two = [](uint32_t s_o){
        std::vector<uint32_t> divisors = divisors_up_to_imm8(s_o);
        std::sort(divisors.begin(), divisors.end());
        auto divisors_power_of_two_view = divisors | std::views::filter([s_o](const auto& t)
        {
            uint32_t quotient = s_o / t;
            return (quotient > 0) && ((quotient & (quotient - 1)) == 0);
        });
        std::vector<uint32_t> divisors_power_of_two;
        std::ranges::copy(divisors_power_of_two_view, std::back_inserter(divisors_power_of_two));
        return divisors_power_of_two;
    };

    if(stack_offset < ((IMM5-1) << 2))
    {
        variant_instruction instr = instruction_factory.create(MNEMONIC::STORE, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(virtual_register), ConstOperand(stack_offset)});
        new_instructions.emplace_back(instr);
    }
    else if(stack_offset < IMM8)    //TODO: we can actually do (IMM8 - 1) << 2
    {   
        variant_instruction instr = instruction_factory.create(MNEMONIC::STORE, std::vector<variant_operand>{RegisterOperand(VIRTUAL_R13_REGISTER_NUMBER), RegisterOperand(virtual_register), ConstOperand(stack_offset)});
        new_instructions.emplace_back(instr);
    }
    else
    {
        //we know that the stack offset is a multiple of 4 and therefore a power of 2
        auto divisors_power_of_two = get_divisors_power_of_two(stack_offset);

        if(!divisors_power_of_two.empty())
        {
            new_instructions.emplace_back(
                instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), ConstOperand(divisors_power_of_two.back())})
            );
            new_instructions.emplace_back(
                instruction_factory.create(MNEMONIC::SHIFT_LEFT, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), ConstOperand(log2(stack_offset/divisors_power_of_two.back()))})
            );
        }
        else
        {
            uint32_t add_offset = 4;
            divisors_power_of_two = get_divisors_power_of_two(stack_offset - add_offset);
            while(divisors_power_of_two.empty())
            {
                add_offset += 4;
                divisors_power_of_two = get_divisors_power_of_two(stack_offset - add_offset);
            }
            
            assert(!divisors_power_of_two.empty());
            assert(add_offset < 255);
            new_instructions.emplace_back(
                instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), ConstOperand(divisors_power_of_two.back())})
            );
            new_instructions.emplace_back(
                instruction_factory.create(MNEMONIC::SHIFT_LEFT, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), ConstOperand(log2((stack_offset-4)/divisors_power_of_two.back()))})
            );
            new_instructions.emplace_back(
                instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), ConstOperand(add_offset)})
            );
        }
        new_instructions.emplace_back(
            instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(VIRTUAL_R13_REGISTER_NUMBER), RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER)})
        );
        new_instructions.emplace_back(
            instruction_factory.create(MNEMONIC::STORE, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(virtual_register)})
        );
        new_instructions.emplace_back(
            instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(VIRTUAL_R13_REGISTER_NUMBER), ConstOperand(0)})
        );
    }

    return new_instructions;
}

std::vector<variant_instruction> create_spill_move(const uint32_t from_virtual_register, uint32_t to_virtual_register)
{
    InstructionFactory instruction_factory;
    std::vector<variant_instruction> new_instructions;

    new_instructions.emplace_back
    (
        instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{RegisterOperand(to_virtual_register), RegisterOperand(from_virtual_register)})
    );

    return new_instructions;
}

std::vector<FunctionInstruction> insert_spill(std::vector<FunctionInstruction>&& instructions, const Stack& stack, const std::vector<LivenessInterval>& liveness_intervals)
{
    for(const auto& liveness_interval: liveness_intervals)
    {
        if(!liveness_interval.get_opt_hard_register().has_value())
        {
            continue;
        }


        //spill loads
        if((liveness_interval.get_start_id() % 2 == 1))
        {
            uint32_t spill_instr_id = liveness_interval.get_start_id();

            uint32_t stack_offset = stack.get_stack_address_by_register(liveness_interval.get_virtual_register());

            std::vector<variant_instruction> new_instructions = create_spill_load(stack_offset, liveness_interval.get_virtual_register());
            std::vector<FunctionInstruction> new_function_instructions;
            for(const auto& new_instruction: new_instructions)
            {
                new_function_instructions.emplace_back(FunctionInstruction(new_instruction, spill_instr_id));
            }

            auto it_instructions = std::find_if(instructions.begin(), instructions.end(), [instr_id = spill_instr_id + 1](const auto& t){return t.m_instruction_id == instr_id;});
            assert(it_instructions != instructions.end());
            instructions.insert(it_instructions, new_function_instructions.cbegin(), new_function_instructions.cend());

        }




        

        //splill stores
        if((liveness_interval.get_end_id() % 2 == 1) && !optimize_spill_store(instructions, liveness_interval))
        {
            uint32_t spill_instr_id = liveness_interval.get_end_id();

            uint32_t stack_offset = stack.get_stack_address_by_register(liveness_interval.get_virtual_register());
            std::vector<variant_instruction> new_instructions = create_spill_store(stack_offset, liveness_interval.get_virtual_register());
            std::vector<FunctionInstruction> new_function_instructions;
            for(const auto& new_instruction: new_instructions)
            {
                new_function_instructions.emplace_back(FunctionInstruction(new_instruction, spill_instr_id));
            }

            auto it_instructions = std::find_if(instructions.begin(), instructions.end(), [instr_id = spill_instr_id + 1](const auto& t){return t.m_instruction_id == instr_id;});
            assert(it_instructions != instructions.end());
            instructions.insert(it_instructions, new_function_instructions.cbegin(), new_function_instructions.cend());

        }




    }

    return std::move(instructions);
}


LivenessInterval get_interval_of_parent_at(const std::vector<LivenessInterval>& intervals, const uint32_t virtual_register, const uint32_t instr_id)
{

    LivenessInterval parent = *std::find_if(intervals.cbegin(), intervals.cend(), [virtual_register](const auto& t){return t.get_virtual_register() == virtual_register;});
    std::vector<uint32_t> children;
    parent.rec_get_split_children(children, intervals);

    //the interval has not been split
    if(children.size() == 1) 
    {
        return parent;
    }

    for(const auto& child: children)
    {
        LivenessInterval curr = *std::find_if(intervals.cbegin(), intervals.cend(), [child](const auto& t){return t.get_virtual_register() == child;});
        if(curr.covers(instr_id))
        {
            return curr;
        }
    }
    assert(false);
}

std::vector<ResolveMapping> resolve_mappings(const std::vector<ResolveData>& resolve_datas, const Stack& stack)
{
    std::vector<ResolveMapping> mappings;
    //depending on how we filter, two intervals that are both in memory might be marked as resolves. we first filter them
    auto resolve_datas_without_memory_to_memory = resolve_datas 
    | std::views::filter([](const auto& t){return t.m_from_interval.get_opt_hard_register().has_value() || t.m_to_interval.get_opt_hard_register().has_value();});

    for(const auto& resolve_data: resolve_datas_without_memory_to_memory)
    {
        std::vector<variant_instruction> new_instructions;
        uint32_t insertion_instruction_id;
        std::optional<EdgeBlock> edge_block = std::nullopt;

        if(!resolve_data.m_from_interval.get_opt_hard_register().has_value() && resolve_data.m_to_interval.get_opt_hard_register().has_value()) //load
        {
            uint32_t stack_offset = stack.get_stack_address_by_register(resolve_data.m_from_interval.get_virtual_register());
            new_instructions = create_spill_load(stack_offset, resolve_data.m_to_interval.get_virtual_register());
            insertion_instruction_id = resolve_data.m_to_first_id + 2;
        }
        else if(resolve_data.m_from_interval.get_opt_hard_register().has_value() && !resolve_data.m_to_interval.get_opt_hard_register().has_value()) //store
        {
            uint32_t stack_offset = stack.get_stack_address_by_register(resolve_data.m_to_interval.get_virtual_register());
            new_instructions = create_spill_store(stack_offset, resolve_data.m_from_interval.get_virtual_register());
            insertion_instruction_id = resolve_data.m_from_last_id;
        }
        else if(resolve_data.m_from_interval.get_opt_hard_register().has_value() && resolve_data.m_to_interval.get_opt_hard_register().has_value()) //move
        {
            new_instructions = create_spill_move(resolve_data.m_from_interval.get_virtual_register(), resolve_data.m_to_interval.get_virtual_register());
            insertion_instruction_id = resolve_data.m_from_last_id;
        }
        else
        {

            assert(false);
        }


        //decide if a edge block is required
        if(resolve_data.m_requires_edge_block)
        {
            edge_block = EdgeBlock(resolve_data.m_from_bb_number, resolve_data.m_to_bb_number);
            insertion_instruction_id = resolve_data.m_to_first_id;
        }

        auto it_mappings = std::find_if(mappings.begin(), mappings.end(), [insertion_instruction_id](const auto& t){return t.m_insertion_instruction_id == insertion_instruction_id;});
        if(it_mappings != mappings.cend())
        {
            it_mappings->m_instructions.insert(it_mappings->m_instructions.end(), new_instructions.begin(), new_instructions.end());
        }
        else
        {
            mappings.emplace_back(ResolveMapping(new_instructions, insertion_instruction_id, edge_block));
        }

    }
    return mappings;
}

std::vector<FunctionInstruction> insert_mappings(std::vector<FunctionInstruction>&& instructions, const std::vector<ResolveMapping>& mappings)
{
    InstructionFactory instruction_factory;

    //add all resolves that do not require a edge basic block to the instructions
    auto mappings_without_edge_block = mappings
    | std::views::filter([](const auto& t){return !t.m_edge_block.has_value();});

    for(const auto& mapping: mappings_without_edge_block)
    {
        auto it_instruction = std::find_if(instructions.begin(), instructions.end(), [id = mapping.m_insertion_instruction_id](const auto& t){return t.m_instruction_id == id;});
        assert(it_instruction != instructions.end());

        std::vector<FunctionInstruction> new_function_instructions;
        for(const auto& new_instruction: mapping.m_instructions)
        {
            new_function_instructions.emplace_back(FunctionInstruction(new_instruction, mapping.m_insertion_instruction_id - 1));
        }

        instructions.insert(it_instruction, new_function_instructions.begin(), new_function_instructions.end());   
    }

    //add all resolves that do require a edge basic block to the instructions
    auto mappings_with_edge_block = mappings
    | std::views::filter([](const auto& t){return t.m_edge_block.has_value();});

    std::map<std::tuple<uint32_t, uint32_t>, uint32_t> edge_to_bb_number;

    for(const auto& mapping: mappings_with_edge_block)
    {
        uint32_t from_bb_number = mapping.m_edge_block.value().m_from_bb_number;
        uint32_t to_bb_number = mapping.m_edge_block.value().m_to_bb_number;

        uint32_t edge_bb_number;
        if(edge_to_bb_number.find(std::make_tuple(from_bb_number, to_bb_number)) != edge_to_bb_number.end())
        {
            edge_bb_number = edge_to_bb_number.find(std::make_tuple(from_bb_number, to_bb_number))->second;
        }
        else
        {
            edge_bb_number = get_highest_bb_number(instructions) + 1;
            edge_to_bb_number.insert(std::make_pair(std::make_tuple(from_bb_number, to_bb_number), edge_bb_number));
        }

        //search for the edge bb header
        auto it_edge_bb_number_instruction = std::find_if(instructions.begin(), instructions.end(), [edge_bb_number](const auto& t){return instruction_is_basic_block_header(t.m_instruction) && (get_basic_block_header_instruction(t.m_instruction).get_label().get_data() == edge_bb_number);});
        
        if(it_edge_bb_number_instruction != instructions.end())
        {

            std::vector<FunctionInstruction> new_function_instructions;
            for(const auto& new_instruction: mapping.m_instructions)
            {
                new_function_instructions.emplace_back(FunctionInstruction(new_instruction, it_edge_bb_number_instruction->m_instruction_id));
            }

            instructions.insert(std::next(it_edge_bb_number_instruction), new_function_instructions.begin(), new_function_instructions.end());

        }
        else
        {

            //change the destination of from to the new edge basic block 
            auto it_from_bb_instruction = std::find_if(instructions.begin(), instructions.end(), [from_bb_number](const auto& t){return instruction_is_basic_block_header(t.m_instruction) && (get_basic_block_header_instruction(t.m_instruction).get_label().get_data() == from_bb_number);});
            auto it_from_bb_jump_instruction = std::find_if(it_from_bb_instruction, instructions.end(), [](const auto& t){return instruction_is_branch_kind(t.m_instruction);});

            MNEMONIC jump_mnemonic = get_conditional_branch_instruction(it_from_bb_jump_instruction->m_instruction).get_mnemonic();
            std::vector<variant_operand> jump_operands = get_conditional_branch_instruction(it_from_bb_jump_instruction->m_instruction).get_operands();
            BasicBlockHeaderOperand jump_target = get_conditional_branch_instruction(it_from_bb_jump_instruction->m_instruction).get_label();

            if(jump_target.get_data() == to_bb_number)
            {
                jump_operands.back() = BasicBlockHeaderOperand(edge_bb_number);
                it_from_bb_jump_instruction->m_instruction = instruction_factory.create(jump_mnemonic, jump_operands);
            }

            //create the new edge basic block
            std::vector<FunctionInstruction> new_function_instructions;
            new_function_instructions.emplace_back
            (
                instruction_factory.create(MNEMONIC::BB, std::vector<variant_operand>{BasicBlockHeaderOperand(edge_bb_number)}),
                mapping.m_insertion_instruction_id - 1
            );
            for(const auto& new_instruction: mapping.m_instructions)
            {
                new_function_instructions.emplace_back(FunctionInstruction(new_instruction, mapping.m_insertion_instruction_id - 1));
            }
            new_function_instructions.emplace_back
            (
                instruction_factory.create(MNEMONIC::JUMP, std::vector<variant_operand>{BasicBlockHeaderOperand(to_bb_number)}),
                mapping.m_insertion_instruction_id - 1
            );

            //there is no edge_block so we insert right before the to_block
            auto it_instruction = std::find_if(instructions.begin(), instructions.end(), [id = mapping.m_insertion_instruction_id](const auto& t){return t.m_instruction_id == id;});

            instructions.insert(it_instruction, new_function_instructions.begin(), new_function_instructions.end());

        }

    }

    return std::move(instructions);
}



void sca_postprocessing(Function& function, LivenessAnalysis& analysis)
{

    while(true)
    {
        try
        {
            std::vector<variant_instruction> instructions = function.emit_instructions();
            instructions = add_virtual_instructions(std::move(instructions), function.get_meta());
            auto [processed_instructions, annotation_tracker] = symbolic_execution(instructions, IfaSymbolicHandler());

            processed_instructions = remove_virtual_instructions(std::move(processed_instructions));

            LeakageEvaluatorV2 leakage_evaluator = LeakageEvaluatorV2(function.get_meta().m_sca_order, annotation_tracker, analysis.m_intervals, function.m_instructions.back().m_instruction_id, function.get_meta().m_masking_type, function.m_inputs);
            leakage_evaluator.evaluate();

            function.m_instructions = leakage_evaluator.insert_clears(std::move(function.m_instructions));

            break;
        }
        catch(const IntervalSplitting& e)
        {
            auto interval_to_split = std::find_if(analysis.m_intervals.begin(), analysis.m_intervals.end(), [e](const auto& t){return t.get_virtual_register() == e.m_virtual_register_of_interval;});
            assert(interval_to_split != analysis.m_intervals.end());
            SplitInterval split_intervals = interval_to_split->split(e.m_split_position);

            uint32_t hard_register_of_split_interval = interval_to_split->get_hard_register();
            //remove the original interval and insert the new intervals
            analysis.m_intervals.erase(interval_to_split);


            analysis.m_intervals.emplace_back(split_intervals.interval_before_split_position.value().with_hard_register_number(hard_register_of_split_interval));
            analysis.m_intervals.emplace_back(split_intervals.interval_fully_in_memory.value());
            
            if(split_intervals.interval_after_split_position.has_value())
            {
                analysis.m_intervals.emplace_back(split_intervals.interval_after_split_position.value().with_hard_register_number(hard_register_of_split_interval));
            }

            function.m_instructions = replace_virtual_split_registers(std::move(function.m_instructions), analysis.m_intervals);
            function.m_function_variables = update_virtual_split_variables(std::move(function.m_function_variables), analysis.m_intervals);
            function.m_stack = assign_split_intervals_stack_position(function.m_stack, analysis.m_intervals);
            function.m_instructions = insert_spill(std::move(function.m_instructions), function.m_stack, analysis.m_intervals);
            function.m_instructions = resolve_data_flow(std::move(function.m_instructions), function.m_stack, function.m_graph, analysis);
            function.m_instructions = align_instruction_ids(std::move(function.m_instructions));
            analysis = recompute_liveness_analysis(function, analysis.m_intervals);
        }
    }

}

std::vector<ResolveMapping> resolve_cycles(std::vector<ResolveMapping>&& mappings, [[maybe_unused]]const std::vector<LivenessInterval>& intervals)
{
    auto get_physical_dest_register = [intervals](const variant_instruction& instruction)
    {
        uint32_t virtual_dest_register = get_register_operand(get_aluonesrc_instruction(instruction).get_operands().at(0)).get_data();
        uint32_t physical_dest_register = std::find_if(intervals.cbegin(), intervals.cend(), [virtual_dest_register](const auto& interval){return interval.get_virtual_register() == virtual_dest_register;})->get_hard_register();
        return physical_dest_register;
    };

    auto get_physical_src_register = [intervals](const variant_instruction& instruction)
    {
        uint32_t virtual_src_register = get_register_operand(get_aluonesrc_instruction(instruction).get_operands().at(1)).get_data();
        uint32_t physical_src_register = std::find_if(intervals.cbegin(), intervals.cend(), [virtual_src_register](const auto& interval){return interval.get_virtual_register() == virtual_src_register;})->get_hard_register();
        return physical_src_register;
    };

    for(auto& mapping: mappings)
    {
        auto movs_view = mapping.m_instructions | std::views::filter([](const auto& t){return instruction_is_aluonesrc_kind(t) && (operand_is_register(get_aluonesrc_instruction(t).get_operands().at(1)));});
        std::vector<variant_instruction> parallel_movs;
        std::ranges::copy(movs_view, std::back_inserter(parallel_movs));

        std::vector<variant_instruction> parallel_movs_no_cycle;
        std::vector<std::vector<variant_instruction>> parallel_mov_cycles;

        //all trivial movs where the source is the destination are moved to the no_cycle container first
        auto mid = std::stable_partition(parallel_movs.begin(), parallel_movs.end(), [get_physical_dest_register, get_physical_src_register, intervals](const auto& t){
            return get_physical_dest_register(t) == get_physical_src_register(t);
        });
        std::move(parallel_movs.begin(), mid, std::back_inserter(parallel_movs_no_cycle));
        parallel_movs.erase(parallel_movs.begin(), mid);
        while(!parallel_movs.empty())
        {
            auto parallel_mov = parallel_movs.at(0);
            parallel_movs.erase(parallel_movs.begin());
            uint32_t start = get_physical_src_register(parallel_mov); 
            uint32_t curr  = get_physical_dest_register(parallel_mov);
            std::vector<variant_instruction> visited_movs = {parallel_mov};
            while(true)
            {
                auto it = std::find_if(parallel_movs.cbegin(), parallel_movs.cend(), [get_physical_src_register, intervals, curr](const auto& t){
                    return get_physical_src_register(t) == curr;
                });

                if(it == parallel_movs.cend())
                {
                     std::ranges::copy(visited_movs | std::views::reverse, std::back_inserter(parallel_movs_no_cycle));
                    break; // no cycle
                }
                curr = get_physical_dest_register(*it);
                if(curr == start) //found cycle
                {
                    visited_movs.emplace_back(*it);
                    parallel_movs.erase(it);

                    parallel_mov_cycles.emplace_back(visited_movs);
                    break;
                }
                visited_movs.emplace_back(*it);
                parallel_movs.erase(it);
            }
        }
        InstructionFactory instruction_factory;
        for(auto& parallel_mov_cycle: parallel_mov_cycles)
        {

            std::sort(parallel_mov_cycle.begin(), parallel_mov_cycle.end(), [get_physical_dest_register, get_physical_src_register](const auto& lhs, const auto& rhs){
                return get_physical_src_register(lhs) == get_physical_dest_register(rhs);
            });

            std::vector<variant_operand> operands = get_aluonesrc_instruction(parallel_mov_cycle.at(0)).get_operands();
            MNEMONIC mnemonic = get_aluonesrc_instruction(parallel_mov_cycle.at(0)).get_mnemonic();

            std::vector<variant_operand> first_operands = operands;
            first_operands.at(0) = RegisterOperand(VIRTUAL_FREE_SPILL_REGISTER);
            parallel_mov_cycle.at(0) = instruction_factory.create(mnemonic, first_operands);

            std::vector<variant_operand> last_operands = operands;
            last_operands.at(1) = RegisterOperand(VIRTUAL_FREE_SPILL_REGISTER);
            parallel_mov_cycle.emplace_back(instruction_factory.create(mnemonic, last_operands));
        }

        //final step: remove all movs from the mapping and insert the newly ordered movs
        auto it_mapping = mapping.m_instructions.erase(
            std::remove_if(mapping.m_instructions.begin(), mapping.m_instructions.end(), [](const auto& t){
                return instruction_is_aluonesrc_kind(t) && (operand_is_register(get_aluonesrc_instruction(t).get_operands().at(1)));
            }),
            mapping.m_instructions.end()
        );

        for(const auto& parallel_mov_cycle: parallel_mov_cycles)
        {
            it_mapping = mapping.m_instructions.insert(it_mapping, parallel_mov_cycle.begin(), parallel_mov_cycle.end());

        }

        mapping.m_instructions.insert(it_mapping, parallel_movs_no_cycle.begin(), parallel_movs_no_cycle.end());

    }

    return std::move(mappings);
}

std::vector<FunctionInstruction> resolve_data_flow(std::vector<FunctionInstruction>&& instructions, const Stack& stack, const Graph& graph, const LivenessAnalysis& analysis)
{
    std::vector<ResolveMapping> mappings;
    auto bb_start = instructions.begin();
    while(bb_start != instructions.end())
    {

        uint32_t bb_number = get_basic_block_header_instruction(bb_start->m_instruction).get_label().get_data();
        uint32_t from_last_id = std::find_if(std::next(bb_start), std::prev(instructions.end()), [](const auto& t){return instruction_is_branch_kind(t.m_instruction);})->m_instruction_id;

        for(const auto& successor_bb_number: graph.get_successors_of(bb_number))
        {
            std::vector<ResolveData> resolve_datas;

            uint32_t to_first_id = std::find_if(instructions.begin(), instructions.end(), [successor_bb_number](const auto& t){return instruction_is_basic_block_header(t.m_instruction) && (get_basic_block_header_instruction(t.m_instruction).get_label().get_data() == successor_bb_number);})->m_instruction_id;
            std::set<uint32_t> live_in = analysis.m_global_live.at(successor_bb_number).get_live_in();
            //get live_in of successor
            for(uint32_t reg: live_in)
            {
                LivenessInterval from_interval = get_interval_of_parent_at(analysis.m_intervals, reg, from_last_id);
                LivenessInterval to_interval = get_interval_of_parent_at(analysis.m_intervals, reg, to_first_id);
                if(from_interval.get_virtual_register() != to_interval.get_virtual_register())
                {

                    bool requires_edge_block = graph.get_successors_of(bb_number).size() != 1;

                    resolve_datas.emplace_back(ResolveData(from_interval, to_interval, bb_number, successor_bb_number, from_last_id, to_first_id, requires_edge_block));
                }
            }

            std::vector<ResolveMapping> new_mappings = resolve_mappings(resolve_datas, stack);
            mappings.insert(mappings.end(), new_mappings.begin(), new_mappings.end());

        }

        bb_start = std::find_if(std::next(bb_start), instructions.end(), [](const auto& t){return instruction_is_basic_block_header(t.m_instruction);});
    }
    mappings = resolve_cycles(std::move(mappings), analysis.m_intervals);
    instructions = insert_mappings(std::move(instructions), mappings);
    return std::move(instructions);
}

std::vector<FunctionInstruction> replace_virtual_split_registers(std::vector<FunctionInstruction>&& instructions, const std::vector<LivenessInterval>& intervals)
{
    for(auto& instruction: instructions)
    {
        instruction.m_instruction = std::visit([intervals, instruction_id = instruction.m_instruction_id](const auto& t){ return replace_virtual_split_registers(t, intervals, instruction_id);}, instruction.m_instruction);
    }

    return std::move(instructions);
}


variant_instruction replace_virtual_split_registers(NilInstruction instruction, [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id)
{
    return instruction;
}

variant_instruction replace_virtual_split_registers(ALUOneSrcInstruction instruction, [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id)
{
    InstructionFactory instruction_factory;
    std::vector<variant_operand> operands = instruction.get_operands();
    for(auto& operand: operands | std::views::filter([](const auto& t){return operand_is_register(t);}))
    {
        auto parent_interval = std::find_if(intervals.cbegin(), intervals.cend(), [register_number = get_register_operand(operand).get_data()](const auto& t){return t.get_virtual_register() == register_number;});
        if(parent_interval == intervals.cend()) //during postprocessing we may have inserted instructions with special registers that are not in the intervals
        {
            continue;
        }
        std::vector<uint32_t> split_register_numbers;
        parent_interval->rec_get_split_children(split_register_numbers, intervals);

        auto it_replace_interval = std::ranges::find_if(intervals, [split_register_numbers, instruction_id](const auto& interval){
            return std::ranges::any_of(split_register_numbers, [interval, instruction_id](const auto& split_register_number){
                return (interval.get_virtual_register() == split_register_number) && interval.is_use_point(instruction_id);
            });
        });

        if(it_replace_interval == intervals.end())
        {
            continue; //we might not find a interval for a virtual register with a registered use point based on the fact that the insertion of resolve_data_flow instructions and spill instructions do not add use points to the intervals
        }

        operand = RegisterOperand(it_replace_interval->get_virtual_register());
    }

    return instruction_factory.create(instruction.get_mnemonic(), operands);
}

variant_instruction replace_virtual_split_registers(ALUTwoSrcInstruction instruction, [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id)
{
    InstructionFactory instruction_factory;
    std::vector<variant_operand> operands = instruction.get_operands();
    for(auto& operand: operands | std::views::filter([](const auto& t){return operand_is_register(t);}))
    {
        auto parent_interval = std::find_if(intervals.cbegin(), intervals.cend(), [register_number = get_register_operand(operand).get_data()](const auto& t){return t.get_virtual_register() == register_number;});
        
        if(parent_interval == intervals.cend()) //during postprocessing we may have inserted instructions with special registers that are not in the intervals
        {
            continue;
        }

        std::vector<uint32_t> split_register_numbers;
        parent_interval->rec_get_split_children(split_register_numbers, intervals);


        auto it_replace_interval = std::ranges::find_if(intervals, [split_register_numbers, instruction_id](const auto& interval){
            return std::ranges::any_of(split_register_numbers, [interval, instruction_id](const auto& split_register_number){
                return (interval.get_virtual_register() == split_register_number) && interval.is_use_point(instruction_id);
            });
        });

        if(it_replace_interval == intervals.end())
        {
            continue; //we might not find a interval for a virtual register with a registered use point based on the fact that the insertion of resolve_data_flow instructions and spill instructions do not add use points to the intervals
        }

        operand = RegisterOperand(it_replace_interval->get_virtual_register());
    }

    return instruction_factory.create(instruction.get_mnemonic(), operands);
}

variant_instruction replace_virtual_split_registers(BasicBlockHeaderInstruction instruction, [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id)
{
    return instruction;
}

variant_instruction replace_virtual_split_registers(CallInstruction instruction, [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id)
{
    InstructionFactory instruction_factory;

    std::vector<variant_operand> parameters = instruction.get_parameters();
    for(auto& parameter: parameters | std::views::filter([](const auto& t){return operand_is_register(t);}))
    {
        auto parent_interval = std::find_if(intervals.cbegin(), intervals.cend(), [register_number = get_register_operand(parameter).get_data()](const auto& t){return t.get_virtual_register() == register_number;});
        assert(parent_interval != intervals.cend());
        std::vector<uint32_t> split_register_numbers;
        parent_interval->rec_get_split_children(split_register_numbers, intervals);


        auto it_replace_interval = std::ranges::find_if(intervals, [split_register_numbers, instruction_id](const auto& interval){
            return std::ranges::any_of(split_register_numbers, [interval, instruction_id](const auto& split_register_number){
                return (interval.get_virtual_register() == split_register_number) && interval.is_use_point(instruction_id);
            });
        });

        if(it_replace_interval == intervals.end())
        {
            continue; //we might not find a interval for a virtual register with a registered use point based on the fact that the insertion of resolve_data_flow instructions and spill instructions do not add use points to the intervals
        }

        parameter = RegisterOperand(it_replace_interval->get_virtual_register());
    }

    std::vector<variant_operand> operands;
    operands.emplace_back(instruction.get_name());
    operands.emplace_back(instruction.get_return());
    operands.insert(operands.end(), parameters.begin(), parameters.end());

    return instruction_factory.create(instruction.get_mnemonic(), operands);
}

variant_instruction replace_virtual_split_registers(ConditionalBranchInstruction instruction, [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id)
{
    InstructionFactory instruction_factory;
    std::vector<variant_operand> operands = instruction.get_operands();
    for(auto& operand: operands | std::views::filter([](const auto& t){return operand_is_register(t);}))
    {
        auto parent_interval = std::find_if(intervals.cbegin(), intervals.cend(), [register_number = get_register_operand(operand).get_data()](const auto& t){return t.get_virtual_register() == register_number;});
        assert(parent_interval != intervals.cend());
        std::vector<uint32_t> split_register_numbers;
        parent_interval->rec_get_split_children(split_register_numbers, intervals);


        auto it_replace_interval = std::ranges::find_if(intervals, [split_register_numbers, instruction_id](const auto& interval){
            return std::ranges::any_of(split_register_numbers, [interval, instruction_id](const auto& split_register_number){
                return (interval.get_virtual_register() == split_register_number) && interval.is_use_point(instruction_id);
            });
        });

        if(it_replace_interval == intervals.end())
        {
            continue; //we might not find a interval for a virtual register with a registered use point based on the fact that the insertion of resolve_data_flow instructions and spill instructions do not add use points to the intervals
        }

        operand = RegisterOperand(it_replace_interval->get_virtual_register());
    }

    return instruction_factory.create(instruction.get_mnemonic(), operands);
}

variant_instruction replace_virtual_split_registers(LoadInstruction instruction, [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id)
{
    InstructionFactory instruction_factory;
    std::vector<variant_operand> operands = instruction.get_operands();
    for(auto& operand: operands | std::views::filter([](const auto& t){return operand_is_register(t);}))
    {
        auto parent_interval = std::find_if(intervals.cbegin(), intervals.cend(), [register_number = get_register_operand(operand).get_data()](const auto& t){return t.get_virtual_register() == register_number;});
        if(parent_interval == intervals.cend()) //during postprocessing we may have inserted instructions with special registers that are not in the intervals
        {
            continue;
        }
        std::vector<uint32_t> split_register_numbers;
        parent_interval->rec_get_split_children(split_register_numbers, intervals);


        auto it_replace_interval = std::ranges::find_if(intervals, [split_register_numbers, instruction_id](const auto& interval){
            return std::ranges::any_of(split_register_numbers, [interval, instruction_id](const auto& split_register_number){
                return (interval.get_virtual_register() == split_register_number) && interval.is_use_point(instruction_id);
            });
        });

        if(it_replace_interval == intervals.end())
        {
            continue; //we might not find a interval for a virtual register with a registered use point based on the fact that the insertion of resolve_data_flow instructions and spill instructions do not add use points to the intervals
        }

        operand = RegisterOperand(it_replace_interval->get_virtual_register());
    }

    return instruction_factory.create(instruction.get_mnemonic(), operands);
}

variant_instruction replace_virtual_split_registers(LoadDataInstruction instruction, [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id)
{
    InstructionFactory instruction_factory;
    std::vector<variant_operand> operands = instruction.get_operands();
    for(auto& operand: operands | std::views::filter([](const auto& t){return operand_is_register(t);}))
    {
        auto parent_interval = std::find_if(intervals.cbegin(), intervals.cend(), [register_number = get_register_operand(operand).get_data()](const auto& t){return t.get_virtual_register() == register_number;});
        assert(parent_interval != intervals.cend());
        std::vector<uint32_t> split_register_numbers;
        parent_interval->rec_get_split_children(split_register_numbers, intervals);


        auto it_replace_interval = std::ranges::find_if(intervals, [split_register_numbers, instruction_id](const auto& interval){
            return std::ranges::any_of(split_register_numbers, [interval, instruction_id](const auto& split_register_number){
                return (interval.get_virtual_register() == split_register_number) && interval.is_use_point(instruction_id);
            });
        });

        if(it_replace_interval == intervals.end())
        {
            continue; //we might not find a interval for a virtual register with a registered use point based on the fact that the insertion of resolve_data_flow instructions and spill instructions do not add use points to the intervals
        }

        operand = RegisterOperand(it_replace_interval->get_virtual_register());
    }

    return instruction_factory.create(instruction.get_mnemonic(), operands);
}

variant_instruction replace_virtual_split_registers(ReturnInstruction instruction, [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id)
{
    return instruction;
}

variant_instruction replace_virtual_split_registers(StackInstruction instruction, [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id)
{
    return instruction;
}

variant_instruction replace_virtual_split_registers(StoreInstruction instruction, [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id)
{
    InstructionFactory instruction_factory;
    std::vector<variant_operand> operands = instruction.get_operands();
    for(auto& operand: operands | std::views::filter([](const auto& t){return operand_is_register(t);}))
    {
        auto parent_interval = std::find_if(intervals.cbegin(), intervals.cend(), [register_number = get_register_operand(operand).get_data()](const auto& t){return t.get_virtual_register() == register_number;});
        if(parent_interval == intervals.cend()) //during postprocessing we may have inserted instructions with special registers that are not in the intervals
        {
            continue;
        }
        std::vector<uint32_t> split_register_numbers;
        parent_interval->rec_get_split_children(split_register_numbers, intervals);


        auto it_replace_interval = std::ranges::find_if(intervals, [split_register_numbers, instruction_id](const auto& interval){
            return std::ranges::any_of(split_register_numbers, [interval, instruction_id](const auto& split_register_number){
                return (interval.get_virtual_register() == split_register_number) && interval.is_use_point(instruction_id);
            });
        });

        if(it_replace_interval == intervals.end())
        {
            continue; //we might not find a interval for a virtual register with a registered use point based on the fact that the insertion of resolve_data_flow instructions and spill instructions do not add use points to the intervals
        }

        operand = RegisterOperand(it_replace_interval->get_virtual_register());
    }

    return instruction_factory.create(instruction.get_mnemonic(), operands);
}

variant_instruction replace_virtual_split_registers(UnconditionalJumpInstruction instruction, [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id)
{
    return instruction;
}

variant_instruction replace_virtual_split_registers(BranchExchangeInstruction instruction, [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id)
{
    return instruction;
}

variant_instruction replace_virtual_split_registers(VirtualAnnotationInstruction instruction, [[maybe_unused]]const std::vector<LivenessInterval>& intervals, [[maybe_unused]]const uint32_t instruction_id)
{
    return instruction;
}



variant_instruction replace_virtual_with_physical_registers(NilInstruction instruction,                 [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register)
{
    return instruction;
}
variant_instruction replace_virtual_with_physical_registers(ALUOneSrcInstruction instruction,           [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register)
{
    InstructionFactory instruction_factory;
    std::vector<variant_operand> operands = instruction.get_operands();
    for(auto& operand: operands | std::views::filter([](const auto& t){return operand_is_register(t);}))
    {
        operand = RegisterOperand(virtual_to_physical_register.find(get_register_operand(operand).get_data())->second);
    }

    return instruction_factory.create(instruction.get_mnemonic(), operands);
}
variant_instruction replace_virtual_with_physical_registers(ALUTwoSrcInstruction instruction,           [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register)
{
    InstructionFactory instruction_factory;
    std::vector<variant_operand> operands = instruction.get_operands();
    for(auto& operand: operands | std::views::filter([](const auto& t){return operand_is_register(t);}))
    {
        operand = RegisterOperand(virtual_to_physical_register.find(get_register_operand(operand).get_data())->second);
    }

    return instruction_factory.create(instruction.get_mnemonic(), operands);
}
variant_instruction replace_virtual_with_physical_registers(BasicBlockHeaderInstruction instruction,    [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register)
{
    return instruction;
}

variant_instruction replace_virtual_with_physical_registers(BranchExchangeInstruction instruction,      [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register)
{
    InstructionFactory instruction_factory;
    std::vector<variant_operand> operands = instruction.get_operands();
    for(auto& operand: operands | std::views::filter([](const auto& t){return operand_is_register(t);}))
    {
        operand = RegisterOperand(virtual_to_physical_register.find(get_register_operand(operand).get_data())->second);
    }

    return instruction_factory.create(instruction.get_mnemonic(), operands);
}

variant_instruction replace_virtual_with_physical_registers(CallInstruction instruction,                [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register)
{
    return instruction;
}
variant_instruction replace_virtual_with_physical_registers(ConditionalBranchInstruction instruction,   [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register)
{
    InstructionFactory instruction_factory;
    std::vector<variant_operand> operands = instruction.get_operands();
    for(auto& operand: operands | std::views::filter([](const auto& t){return operand_is_register(t);}))
    {
        operand = RegisterOperand(virtual_to_physical_register.find(get_register_operand(operand).get_data())->second);
    }

    return instruction_factory.create(instruction.get_mnemonic(), operands);
}
variant_instruction replace_virtual_with_physical_registers(LoadInstruction instruction,                [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register)
{
    InstructionFactory instruction_factory;
    std::vector<variant_operand> operands = instruction.get_operands();
    for(auto& operand: operands | std::views::filter([](const auto& t){return operand_is_register(t);}))
    {
        operand = RegisterOperand(virtual_to_physical_register.find(get_register_operand(operand).get_data())->second);
    }

    return instruction_factory.create(instruction.get_mnemonic(), operands);
}
variant_instruction replace_virtual_with_physical_registers(LoadDataInstruction instruction,            [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register)
{
    InstructionFactory instruction_factory;
    std::vector<variant_operand> operands = instruction.get_operands();
    for(auto& operand: operands | std::views::filter([](const auto& t){return operand_is_register(t);}))
    {
        operand = RegisterOperand(virtual_to_physical_register.find(get_register_operand(operand).get_data())->second);
    }

    return instruction_factory.create(instruction.get_mnemonic(), operands);
}

variant_instruction replace_virtual_with_physical_registers(ReturnInstruction instruction,              [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register)
{
    return instruction;
}

variant_instruction replace_virtual_with_physical_registers(StackInstruction instruction,              [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register)
{
    InstructionFactory instruction_factory;
    std::vector<variant_operand> operands = instruction.get_operands();
    std::set<uint32_t> used_physical_register_numbers;
    for(const auto& operand: operands)
    {
        used_physical_register_numbers.insert(virtual_to_physical_register.find(get_register_operand(operand).get_data())->second);
    }

    used_physical_register_numbers.insert(R7);
    used_physical_register_numbers.erase(R12);

    //TODO: if all used registers are required to be saved remove this loop
    if(instruction.get_mnemonic() == MNEMONIC::PUSH)
    {
        used_physical_register_numbers.insert(R14);
    }
    if(instruction.get_mnemonic() == MNEMONIC::POP)
    {
        used_physical_register_numbers.insert(R15);
    }

    operands.clear();

    for(const auto& used_physical_register_number: used_physical_register_numbers)
    {
        operands.emplace_back(RegisterOperand(used_physical_register_number));
    }


    return instruction_factory.create(instruction.get_mnemonic(), operands);
}


variant_instruction replace_virtual_with_physical_registers(StoreInstruction instruction,               [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register)
{
    InstructionFactory instruction_factory;
    std::vector<variant_operand> operands = instruction.get_operands();
    for(auto& operand: operands | std::views::filter([](const auto& t){return operand_is_register(t);}))
    {
        operand = RegisterOperand(virtual_to_physical_register.find(get_register_operand(operand).get_data())->second);
    }

    return instruction_factory.create(instruction.get_mnemonic(), operands);
}

variant_instruction replace_virtual_with_physical_registers(UnconditionalJumpInstruction instruction,   [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register)
{
    return instruction;
}
variant_instruction replace_virtual_with_physical_registers(VirtualAnnotationInstruction instruction,   [[maybe_unused]]const std::map<uint32_t, uint32_t> virtual_to_physical_register)
{
    return instruction;
}

std::vector<FunctionInstruction> instruction_cleanup(std::vector<FunctionInstruction>&& instructions)
{
    //move instructions where source and destination are the same can be removed
    std::erase_if(instructions, [](const auto& instruction)
    {
        return std::visit([](const auto& instr){
                using T = std::decay_t<decltype(instr)>;

                std::vector<variant_operand> operands = instr.get_operands();

                if constexpr (std::is_same_v<T, ALUOneSrcInstruction>) 
                {
                    bool is_move = (instr.get_mnemonic() == MNEMONIC::MOV) || (instr.get_mnemonic() == MNEMONIC::FUNC_MOV);
                    bool is_same_register = (operand_is_register(operands.at(0)) && operand_is_register(operands.at(1))) && (get_register_operand(operands.at(0)).get_data() == get_register_operand(operands.at(1)).get_data());

                    return is_move && is_same_register;
                }
                else if constexpr (std::is_same_v<T,NilInstruction>)
                {
                    return true;
                }
                return false;
         }, instruction.m_physical_instruction);
    });

    //unconditional jump to the directly following basic block can be removed
    for(std::size_t i = 0; i + 1 < instructions.size(); ++i)
    {
        if(!instruction_is_unconditional_branch(instructions.at(i).m_instruction))
        {
            continue;
        }

        uint32_t branch_bb_number = get_unconditional_branch_instruction(instructions.at(i).m_instruction).get_label().get_data();
        assert(instruction_is_basic_block_header(instructions.at(i+1).m_instruction));
        uint32_t next_bb_header_number = get_basic_block_header_instruction(instructions.at(i+1).m_instruction).get_label().get_data();

        if(branch_bb_number == next_bb_header_number)
        {
            instructions.erase(instructions.begin() + i);
            i -= 1;
        }
    }


    return std::move(instructions);
}

FunctionVariables update_virtual_split_variables(FunctionVariables&& variables, [[maybe_unused]]const std::vector<LivenessInterval>& intervals)
{
    auto split_parents_intervals = 
    intervals 
    | std::views::filter([](const auto& t){return !t.has_parent() && t.has_children();});

    for(const auto& split_parent_interval: split_parents_intervals)
    {
        //collect all children
        std::vector<uint32_t> split_registers;
        split_parent_interval.rec_get_split_children(split_registers, intervals);

        uint32_t split_parent_register = split_registers.at(0);
        split_registers.erase(split_registers.begin());
        assert(variables.contains_register(split_parent_register));
        std::string split_parent_name = variables.get_name_by_virtual_register(split_parent_register);

        for(const auto& child: split_registers)
        {
            variables.add_virtual_register_to_name(child, split_parent_name);
        }
    }
    return std::move(variables);
}


std::set<uint32_t> collect_used_register_numbers(const std::vector<FunctionInstruction>& instructions)
{
    return std::accumulate(instructions.cbegin(), instructions.cend(), std::set<uint32_t>{}, 
    [](std::set<uint32_t> acc, const auto& function_instruction)
    {
        std::visit([&acc](const auto& instr){
            std::vector<variant_operand> operands = instr.get_operands();

            for(const auto& operand: operands | std::views::filter([](const auto& t){return operand_is_register(t);}))
            {
                acc.insert(get_register_operand(operand).get_data());
            }

        }, function_instruction.m_instruction);

        return acc;

    }
    );
}

uint32_t instruction_byte_size(const variant_instruction& instr)
{
    if(instruction_is_basic_block_header(instr)) return 0;
    if(instruction_is_call_kind(instr))          return 4;
    return 2;
}

int32_t signed_byte_offset_to_target(const std::vector<FunctionInstruction>& instructions, size_t branch_idx)
{
    auto cond = get_conditional_branch_instruction(instructions[branch_idx].m_instruction);
    auto target_label = cond.get_label();

    auto it_target = std::ranges::find_if(instructions, [&target_label](const auto& fi){
        return instruction_is_basic_block_header(fi.m_instruction)
            && get_basic_block_header_instruction(fi.m_instruction).get_label() == target_label;
    });

    size_t target_idx = static_cast<size_t>(std::distance(instructions.cbegin(), it_target));

    if(target_idx < branch_idx)
    {
        auto slice = std::views::counted(instructions.cbegin() + static_cast<ptrdiff_t>(target_idx),
                                         static_cast<ptrdiff_t>(branch_idx - target_idx));
        return -static_cast<int32_t>(std::ranges::fold_left(
            slice | std::views::transform([](const auto& fi){ return instruction_byte_size(fi.m_instruction); }),
            uint32_t{0}, std::plus<>{}));
    }
    else
    {
        auto slice = std::views::counted(instructions.cbegin() + static_cast<ptrdiff_t>(branch_idx),
                                         static_cast<ptrdiff_t>(target_idx - branch_idx));
        return static_cast<int32_t>(std::ranges::fold_left(
            slice | std::views::transform([](const auto& fi){ return instruction_byte_size(fi.m_instruction); }),
            uint32_t{0}, std::plus<>{}));
    }
}

std::optional<uint32_t> find_free_register(const std::vector<LivenessInterval>& intervals, uint32_t instruction_id)
{
    auto in_use = [&](uint32_t r){
        return std::ranges::any_of(intervals, [&](const auto& iv){
            return (iv.covers(instruction_id)) && iv.get_hard_register() == r;
        });
    };
    auto free = std::views::iota(uint32_t{R0}, uint32_t{R7})
              | std::views::filter([&](uint32_t r){ return !in_use(r); });

    auto it = std::ranges::begin(free);
    return it == std::ranges::end(free) ? std::nullopt : std::optional{*it};
}

void insert_trampoline_jumps(Function& function, LivenessAnalysis& analysis)
{
    InstructionFactory instruction_factory;

    std::vector<FunctionInstruction> instructions = function.m_instructions;

    bool changed = true;
    while(changed)
    {
        changed = false;

        auto out_of_range_indices =
            std::views::iota(size_t{0}, instructions.size())
          | std::views::filter([&](size_t i){
                return instruction_is_conditional_branch(instructions[i].m_instruction);
            })
          | std::views::filter([&](size_t i){
                int32_t off = signed_byte_offset_to_target(instructions, i);
                return off < -256 || off > 254;
            });

        std::vector<size_t> indices;
        std::ranges::copy(out_of_range_indices, std::back_inserter(indices));
        if(indices.empty()) break;

        changed = true;

        std::vector<std::tuple<uint32_t, uint32_t>> virtual_to_physical_scratch;

        for(auto rit = indices.rbegin(); rit != indices.rend(); ++rit)
        {
            size_t i = *rit;
            auto cond = get_conditional_branch_instruction(instructions[i].m_instruction);
            uint32_t original_target_bb = cond.get_label().get_data();
            uint32_t branch_instruction_id = instructions[i].m_instruction_id;

            // find fall-through BB header after the branch
            auto it_fall_through = std::ranges::find_if(
                instructions.cbegin() + static_cast<ptrdiff_t>(i) + 1,
                instructions.cend(),
                [](const auto& fi){ return instruction_is_basic_block_header(fi.m_instruction); });

            BasicBlockHeaderOperand fall_through_label =
                (it_fall_through != instructions.cend())
                    ? get_basic_block_header_instruction(it_fall_through->m_instruction).get_label()
                    : BasicBlockHeaderOperand(get_highest_bb_number(instructions) + 1);

            bool need_synthetic_fall_through = (it_fall_through == instructions.cend());

            // inverted conditional branch operands: src1, src2, fall_through_label
            std::vector<variant_operand> inverted_operands = cond.get_operands();
            inverted_operands.pop_back();
            inverted_operands.emplace_back(fall_through_label);
            variant_instruction inverted_branch = instruction_factory.create(
                invert_conditional_branch_mnemonic(cond.get_mnemonic()), inverted_operands);

            uint32_t trampoline_bb_label = get_highest_bb_number(instructions) + 1 + (need_synthetic_fall_through ? 1 : 0);

            auto free_reg = find_free_register(analysis.m_intervals, branch_instruction_id);
            assert(free_reg.has_value());
            uint32_t physical_scratch = free_reg.value();
            uint32_t virtual_scratch = get_fresh_virtual_register_number();
            virtual_to_physical_scratch.emplace_back(std::make_tuple(virtual_scratch, physical_scratch));

            // build replacement subsequence (all placeholder ID 0, renumbered later)
            std::vector<FunctionInstruction> replacement;
            replacement.emplace_back(inverted_branch, 0);
            replacement.emplace_back(instruction_factory.create(MNEMONIC::BB, std::vector<variant_operand>{BasicBlockHeaderOperand(trampoline_bb_label)}), 0);
            replacement.emplace_back(instruction_factory.create(MNEMONIC::LOAD_DATA, std::vector<variant_operand>{RegisterOperand(virtual_scratch), LabelOperand(".L" + std::to_string(original_target_bb))}), 0);
            replacement.emplace_back(instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{RegisterOperand(virtual_scratch), RegisterOperand(virtual_scratch), ConstOperand(1)}), 0);
            replacement.emplace_back(instruction_factory.create(MNEMONIC::BX, std::vector<variant_operand>{RegisterOperand(virtual_scratch)}), 0);

            if(need_synthetic_fall_through)
            {
                replacement.emplace_back(instruction_factory.create(MNEMONIC::BB, std::vector<variant_operand>{fall_through_label}), 0);
            }

            // erase old conditional branch at index i, insert replacement
            instructions.erase(instructions.begin() + static_cast<ptrdiff_t>(i));
            instructions.insert(instructions.begin() + static_cast<ptrdiff_t>(i), replacement.begin(), replacement.end());
        }

        instructions = align_instruction_ids(std::move(instructions));
        function.m_instructions = instructions;
        analysis = recompute_liveness_analysis(function, analysis.m_intervals);

        for(const auto& [virtual_scratch, physical_scratch]: virtual_to_physical_scratch)
        {
            auto it = std::find_if(analysis.m_intervals.begin(), analysis.m_intervals.end(), [virtual_scratch](const auto& t){return t.get_virtual_register() == virtual_scratch;});
            assert(it != analysis.m_intervals.end());
            *it = it->with_hard_register_number(physical_scratch);
        }

    }

}

uint32_t get_highest_bb_number(const std::vector<FunctionInstruction>& instructions)
{
    auto bb_header_view = instructions |
    std::views::filter([](const auto& t){return instruction_is_basic_block_header(t.m_instruction);});

    auto highest_bb_number_instr = std::ranges::max_element(bb_header_view, [](const auto& lhs, const auto& rhs){return get_basic_block_header_instruction(lhs.m_instruction).get_label().get_data() < get_basic_block_header_instruction(rhs.m_instruction).get_label().get_data();});
    return get_basic_block_header_instruction(highest_bb_number_instr->m_instruction).get_label().get_data();
};

std::vector<FunctionInstruction> prolog(std::vector<FunctionInstruction>&& instructions, const Stack& stack, std::set<uint32_t> used_register_numbers)
{
    used_register_numbers.insert(VIRTUAL_SP_REGISTER_NUMBER);
    used_register_numbers.erase(VIRTUAL_R13_REGISTER_NUMBER);
    used_register_numbers.erase(VIRTUAL_FREE_SPILL_REGISTER);

    std::vector<variant_operand> used_registers;
    for(const auto& used_register_number: used_register_numbers)
    {
        used_registers.emplace_back(RegisterOperand(used_register_number));
    }

    InstructionFactory instruction_factory;
    std::vector<FunctionInstruction> new_instructions;
    new_instructions.emplace_back
    (
        instruction_factory.create(MNEMONIC::PUSH, used_registers),
        0
    );
    
    if (stack.get_stack_size() > 508)
    {
        uint32_t tmp = stack.get_stack_size();
        while(tmp > 508)
        {
            new_instructions.emplace_back
            (
                instruction_factory.create(MNEMONIC::SUB, std::vector<variant_operand>{RegisterOperand(VIRTUAL_R13_REGISTER_NUMBER), RegisterOperand(VIRTUAL_R13_REGISTER_NUMBER), ConstOperand(508)}),
                0
            );
            tmp -= 508;
        }
        new_instructions.emplace_back
        (
            instruction_factory.create(MNEMONIC::SUB, std::vector<variant_operand>{RegisterOperand(VIRTUAL_R13_REGISTER_NUMBER), RegisterOperand(VIRTUAL_R13_REGISTER_NUMBER), ConstOperand(tmp)}),
            0
        );
    }
    else
    {
        new_instructions.emplace_back
        (
            instruction_factory.create(MNEMONIC::SUB, std::vector<variant_operand>{RegisterOperand(VIRTUAL_R13_REGISTER_NUMBER), RegisterOperand(VIRTUAL_R13_REGISTER_NUMBER), ConstOperand(stack.get_stack_size())}),
            0
        );
    }


    new_instructions.emplace_back
    (
        instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(VIRTUAL_R13_REGISTER_NUMBER), ConstOperand(0)}),
        0
    );

    new_instructions.emplace_back
    (
        instruction_factory.create(MNEMONIC::STORE, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER)}),
        0
    );

    instructions.insert(instructions.begin(), new_instructions.begin(), new_instructions.end());

    return std::move(instructions);
}

std::vector<FunctionInstruction> epilog(std::vector<FunctionInstruction>&& instructions, const Stack& stack, std::set<uint32_t> used_register_numbers)
{
    used_register_numbers.insert(VIRTUAL_SP_REGISTER_NUMBER);
    used_register_numbers.erase(VIRTUAL_R13_REGISTER_NUMBER);
    used_register_numbers.erase(VIRTUAL_FREE_SPILL_REGISTER);

    std::vector<variant_operand> used_registers;
    for(const auto& used_register_number: used_register_numbers)
    {
        used_registers.emplace_back(RegisterOperand(used_register_number));
    }

    InstructionFactory instruction_factory;
    std::vector<FunctionInstruction> new_instructions;
    uint32_t added_instr_offset = 2;

    if(stack.get_stack_size() > IMM8)
    {
        uint32_t load_data_register = *std::find_if(used_register_numbers.begin(), used_register_numbers.end(), [](const auto& t){ return t >= 128; });
        new_instructions.emplace_back
        (
            instruction_factory.create(MNEMONIC::LOAD_DATA, std::vector<variant_operand>{RegisterOperand(load_data_register), LabelOperand(std::to_string(stack.get_stack_size()))}),
            instructions.back().m_instruction_id + added_instr_offset
        );
        added_instr_offset += 2;

        new_instructions.emplace_back
        (
            instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(load_data_register)}),
            instructions.back().m_instruction_id + added_instr_offset
        );
    }
    else
    {
        new_instructions.emplace_back
        (
            instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), ConstOperand(stack.get_stack_size())}),
            instructions.back().m_instruction_id + added_instr_offset
        );
    }
    added_instr_offset += 2;

    
    new_instructions.emplace_back
    (
        instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{RegisterOperand(VIRTUAL_R13_REGISTER_NUMBER), RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER)}),
        instructions.back().m_instruction_id + added_instr_offset

    );

    added_instr_offset += 2;

    new_instructions.emplace_back
    (
        instruction_factory.create(MNEMONIC::POP, used_registers),
        instructions.back().m_instruction_id + added_instr_offset
    );

    instructions.insert(instructions.end(), new_instructions.begin(), new_instructions.end());

    return std::move(instructions);
}
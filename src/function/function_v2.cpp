#include "../../inc/function/function_v2.hpp"
#include <ranges>
#include "../../inc/function/loop_v2.hpp"
#include "../../inc/symbolic/handler/parsing_handler.hpp"
#include "../../inc/symbolic/symbolic_step.hpp"
#include "../../inc/function/architectural_constraints/Armv6m.hpp"
#include "../../inc/function/utils.hpp"

#include <cassert>
#include <regex>
#include <numeric>

Function::Function(const FunctionMeta& meta, const FunctionContent& content) : m_description(meta.m_description), m_inputs(meta.m_inputs), m_function_internal_calls(meta.m_internal_calls), m_function_variables(meta.m_variables), m_data(content.m_data)
{
    this->m_stack = content.m_stack;

    uint32_t instr_id = 0;
    for(const auto& instr: content.m_instructions)
    {
        this->m_instructions.emplace_back(FunctionInstruction(instr, instr_id));
        instr_id += 2;
    }

    this->m_graph = Graph(content.m_instructions);
    this->m_sca_order = meta.m_sca_order;
    this->m_masking_type = meta.m_masking_type;
}

std::vector<variant_instruction> make_jumps_explicit_at_fallthrough(std::vector<variant_instruction>&& instructions)
{
    InstructionFactory instruction_factory;

    auto rit_basic_block_header_instruction = std::find_if(instructions.crbegin(), instructions.crend(), [](const auto& t){return instruction_is_basic_block_header(t);});
    while(rit_basic_block_header_instruction != instructions.crend())
    {
        auto rit_last_instruction_before_basic_block = std::next(rit_basic_block_header_instruction);
        if(rit_last_instruction_before_basic_block == instructions.crend())
        {
            break;
        }

        if(instruction_is_branch_kind(*rit_last_instruction_before_basic_block))
        {
            rit_basic_block_header_instruction = std::find_if(rit_last_instruction_before_basic_block, instructions.crend(), [](const auto& t){return instruction_is_basic_block_header(t);});
            continue;
        }

        BasicBlockHeaderOperand bb_header_operand = std::get<BasicBlockHeaderInstruction>(*rit_basic_block_header_instruction).get_label();
        
        auto it_last_instruction_before_basic_block = instructions.insert((rit_basic_block_header_instruction + 1).base(), instruction_factory.create(MNEMONIC::JUMP, std::vector<variant_operand>{bb_header_operand}));

        rit_last_instruction_before_basic_block = std::make_reverse_iterator(std::next(it_last_instruction_before_basic_block)); 

        rit_basic_block_header_instruction = std::find_if(rit_last_instruction_before_basic_block, instructions.crend(), [](const auto& t){return instruction_is_basic_block_header(t);});

    }
    return std::move(instructions);
}

std::vector<variant_instruction> apply_architectural_constraints(std::vector<variant_instruction>&& instructions)
{
    auto it_instruction = instructions.cbegin();
    while(it_instruction != instructions.cend())
    {
        std::vector<variant_instruction> new_instructions = std::visit([](const auto& instr){return architectural_constraints(instr);}, *it_instruction);
        if(!new_instructions.empty())
        {
            it_instruction = instructions.erase(it_instruction);
            it_instruction = instructions.insert(it_instruction, new_instructions.cbegin(), new_instructions.cend());
            continue;
        }
        it_instruction = std::next(it_instruction);
    }

    return std::move(instructions);
}

std::vector<variant_instruction> remove_dead_moves(std::vector<variant_instruction>&& instructions)
{
    auto instructions_without_dead_moves = instructions | std::views::filter([](const auto& t){
                                                                                                if(!instruction_is_aluonesrc_kind(t))
                                                                                                {
                                                                                                    return true;
                                                                                                }

                                                                                                ALUOneSrcInstruction instruction = get_aluonesrc_instruction(t);
                                                                                                if(instruction.get_mnemonic() != MNEMONIC::MOV)
                                                                                                {
                                                                                                    return true;
                                                                                                }

                                                                                                std::vector<variant_operand> operands = instruction.get_operands();
                                                                                                if(!operand_is_register(operands.at(1)))
                                                                                                {
                                                                                                    return true;
                                                                                                }

                                                                                                return get_register_operand(operands.at(0)).get_data() != get_register_operand(operands.at(1)).get_data();

                                                                                            });
    return std::vector<variant_instruction>(instructions_without_dead_moves.begin(), instructions_without_dead_moves.end());
}

std::vector<variant_instruction> canonicalize_instruction_dependencies(std::vector<variant_instruction>&& instructions)
{
    InstructionFactory instruction_factory;

    auto it_instruction = instructions.cbegin();
    while(it_instruction != instructions.cend())
    {
        if(!instruction_is_alutwosrc_kind(*it_instruction))
        {
            it_instruction = std::next(it_instruction);
            continue;
        }

        ALUTwoSrcInstruction instruction = get_alutwosrc_instruction(*it_instruction);

        switch(instruction.get_mnemonic())
        {
            case MNEMONIC::ADD:
            case MNEMONIC::SUB:
            {
                std::vector<variant_operand> operands = instruction.get_operands();
                variant_operand operand_dest = operands.at(0);
                variant_operand operand_src1 = operands.at(1);
                variant_operand operand_src2 = operands.at(2);

                if(!operand_is_constant(operand_src2))
                {
                    break;
                }
                if(get_constant_operand(operand_src2).get_data() < IMM3)
                {
                    break;
                }
                if(get_register_operand(operand_dest).get_data() == get_register_operand(operand_src1).get_data())
                {
                    break;
                }

                it_instruction = instructions.erase(it_instruction);
                std::vector<variant_instruction> new_instructions;

                new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{operand_dest, operand_src1}));
                new_instructions.emplace_back(instruction_factory.create(instruction.get_mnemonic(), std::vector<variant_operand>{operand_dest, operand_dest, operand_src2}));
                it_instruction = instructions.insert(it_instruction, new_instructions.cbegin(), new_instructions.cend());
                break;
            }
            case MNEMONIC::AND:
            case MNEMONIC::SHIFT_LEFT:
            case MNEMONIC::SHIFT_RIGHT:
            case MNEMONIC::XOR:
            {
                std::vector<variant_operand> operands = instruction.get_operands();
                variant_operand operand_dest = operands.at(0);
                variant_operand operand_src1 = operands.at(1);
                variant_operand operand_src2 = operands.at(2);

                if(!operand_is_register(operand_src1))
                {
                    break;
                }

                if(get_register_operand(operand_dest).get_data() == get_register_operand(operand_src1).get_data())
                {
                    break;
                }

                it_instruction = instructions.erase(it_instruction);

                std::vector<variant_instruction> new_instructions;

                new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{operand_dest, operand_src1}));
                new_instructions.emplace_back(instruction_factory.create(instruction.get_mnemonic(), std::vector<variant_operand>{operand_dest, operand_dest, operand_src2}));
                it_instruction = instructions.insert(it_instruction, new_instructions.cbegin(), new_instructions.cend());

                break;
            }
            case MNEMONIC::MUL:
            {
                std::vector<variant_operand> operands = instruction.get_operands();
                variant_operand operand_dest = operands.at(0);
                variant_operand operand_src1 = operands.at(1);
                variant_operand operand_src2 = operands.at(2);

                if(!operand_is_register(operand_src2))
                {
                    break;
                }

                if(get_register_operand(operand_dest).get_data() == get_register_operand(operand_src2).get_data())
                {
                    break;
                }

                it_instruction = instructions.erase(it_instruction);

                std::vector<variant_instruction> new_instructions;

                new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{operand_dest, operand_src2}));
                new_instructions.emplace_back(instruction_factory.create(instruction.get_mnemonic(), std::vector<variant_operand>{operand_dest, operand_src1, operand_dest}));
                it_instruction = instructions.insert(it_instruction, new_instructions.cbegin(), new_instructions.cend());

                break;
            }
            default: break;
        }

        it_instruction = std::next(it_instruction);

    }


    return std::move(instructions);
}

std::vector<std::string> create_call_argument_annotation_name(const std::vector<FunctionInternalArgument>& call_arguments, const std::vector<variant_operand>& parameter_operands)
{
    std::vector<std::string> parameter_operand_names;

    for(uint32_t i = 0; i < call_arguments.size(); ++i)
    {
        if(call_arguments.at(i).m_annotation.at(0).starts_with("ARG"))
        {
            //replace the arguments ARG<num> with the correct parameters rX
            std::regex token_re(R"(ARG\d+|[\+\-\*\\(\)])");

            std::sregex_iterator begin(call_arguments.at(i).m_annotation.at(0).begin(), call_arguments.at(i).m_annotation.at(0).end(), token_re);
            std::sregex_iterator end;

            std::vector<std::string> tokens;
            std::transform(begin, end, std::back_inserter(tokens), [](const std::smatch& m) { return m.str(); });

            std::vector<std::string> replaced_argument_tokens;
            std::transform(tokens.cbegin(), tokens.cend(), std::back_inserter(replaced_argument_tokens), [parameter_operands](const auto& t) 
            {
                if(!t.starts_with("ARG"))
                {
                    return t;
                }
                else
                {
                    const uint32_t ARG_len = 3;
                    return "r" + std::to_string(get_register_operand(parameter_operands.at(std::stoi(t.substr(ARG_len)))).get_data());
                }
                
            });
            std::string joined_replaced_argument_tokens = std::accumulate(std::next(replaced_argument_tokens.begin()), replaced_argument_tokens.end(), replaced_argument_tokens[0], [](std::string a, const std::string& b) { return a + b; });
            parameter_operand_names.emplace_back(joined_replaced_argument_tokens);
        }
        else
        {
            parameter_operand_names.emplace_back("r" + std::to_string(get_register_operand(parameter_operands.at(i)).get_data()));
        }
    }

    return parameter_operand_names;
}

//TODO: this is a horrible function which does a lot of things, it should be refactored at some point
std::vector<variant_instruction> add_virtual_instructions(std::vector<variant_instruction>&& instructions, const FunctionMeta& function_meta)
{

    InstructionFactory instruction_factory;

    //insert virtual annotation instruction for inputs
    std::vector<variant_instruction> new_instructions;
    uint32_t start_input_registers = VIRTUAL_FIRST_ARGUMENT_REGISTER_NUMBER;
    for (auto [name, type, annotation] : std::views::zip(function_meta.m_inputs.m_names, function_meta.m_inputs.m_types, function_meta.m_inputs.m_annotations)) {
        variant_annotation input_annotation = create_input_annotation(name, type, annotation);
        new_instructions.emplace_back(instruction_factory.create(MNEMONIC::VINPUTANNOTATION, std::vector<variant_operand>{RegisterOperand(start_input_registers), AnnotationOperand(input_annotation)}));
        start_input_registers += 1;
    }


    //insert virtual annotation instruction for stack pointer
    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::VINPUTANNOTATION, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), AnnotationOperand(MemoryAnnotation(0))}));
    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::VINPUTANNOTATION, std::vector<variant_operand>{RegisterOperand(VIRTUAL_R13_REGISTER_NUMBER), AnnotationOperand(MemoryAnnotation(0))}));

    instructions.insert(instructions.cbegin(), new_instructions.cbegin(), new_instructions.cend());

    new_instructions.clear();

    //insert virtual annotation instruction for internal function calls
    auto it_call_instruction = std::find_if(instructions.cbegin(), instructions.cend(), [](const auto& t){return instruction_is_call_kind(t);});
    while(it_call_instruction != instructions.cend())
    {
        CallInstruction call_instruction = get_call_instruction(*it_call_instruction);
        std::vector<variant_operand> parameter_operands = call_instruction.get_parameters();


        const auto [internal_call_arguments, internal_call_return] = function_meta.m_internal_calls.m_internal_calls.find(call_instruction.get_name().get_data())->second;

        std::vector<std::string> parameter_operands_name = create_call_argument_annotation_name(internal_call_arguments, parameter_operands);

        for(const auto& [internal_call_argument, parameter_operand_name, parameter_operand]: std::views::zip(internal_call_arguments, parameter_operands_name, parameter_operands))
        {
            UntiedAnnotation argument_annotation = create_untied_annotation(parameter_operand_name, internal_call_argument.m_annotation);
        
            if(argument_annotation.is_empty())
            {
                continue;
            }
            new_instructions.emplace_back(instruction_factory.create(MNEMONIC::VCALLANNOTATION, std::vector<variant_operand>{parameter_operand, AnnotationOperand(argument_annotation)}));
        
        }


        it_call_instruction = instructions.insert(std::next(it_call_instruction), new_instructions.cbegin(), new_instructions.cend());
        new_instructions.clear();

        it_call_instruction = std::find_if(it_call_instruction, instructions.cend(), [](const auto& t){return instruction_is_call_kind(t);});
    }
    return std::move(instructions);
}

std::vector<variant_instruction> remove_virtual_instructions(std::vector<variant_instruction>&& instructions)
{
    instructions.erase(std::remove_if(instructions.begin(), instructions.end(), [](const auto& t){return instruction_is_virtual_kind(t);}), instructions.end());
    return std::move(instructions);
}

std::pair<std::vector<variant_instruction>,AnnotationTracker> symbolic_execution(std::vector<variant_instruction> instructions, SymbolicHandler symbolic_handler)
{
    auto get_instruction_id = [&instructions](auto it_instruction) {
        // move backward to last non-virtual
        while (it_instruction != instructions.begin() && instruction_is_virtual_kind(*it_instruction)) {
            it_instruction = std::prev(it_instruction);
        }

        // count all non-virtual strictly before it_instruction
        return 2 * std::ranges::count_if(
            std::ranges::subrange(instructions.cbegin(), it_instruction),
            [](auto const& t){ return !instruction_is_virtual_kind(t); }
        );
    };

    AnnotationTracker annotation_tracker;

    auto it_instruction = instructions.cbegin();
    while(it_instruction != instructions.cend())
    {

        //preprocessing
        std::vector<variant_instruction> new_instructions;
        do
        {

            new_instructions = std::visit([&symbolic_handler](const auto& instr){return create_instructions(symbolic_handler, instr);}, *it_instruction);

            symbolic_handler = std::visit([&symbolic_handler](const auto& instr){return update(symbolic_handler, instr);}, *it_instruction);
            it_instruction = instructions.insert(it_instruction, new_instructions.cbegin(), new_instructions.cend());

        } while (!new_instructions.empty());
        
        //symbolically execute the instruction
        std::vector<SymbolicStepAnnotation> symbolic_step_annotations = std::visit([annotation_tracker](const auto& instr){return symbolic_step(instr, annotation_tracker);}, *it_instruction);
        annotation_tracker = update_annotation_tracker(annotation_tracker, symbolic_step_annotations, get_instruction_id(it_instruction));

        //decide which instruction to pick next
        if(instruction_is_unconditional_branch(*it_instruction))
        {
            it_instruction = std::find_if(instructions.cbegin(), instructions.cend(), [bb_label = get_unconditional_branch_instruction(*it_instruction).get_label()](const auto&t){return instruction_is_basic_block_header(t) && get_basic_block_header_instruction(t).get_label() == bb_label;});
            continue;
        }

        if(instruction_is_conditional_branch(*it_instruction))
        {
            bool condition_fulfilled = evaluate_condition(get_conditional_branch_instruction(*it_instruction), annotation_tracker);
            
            if(condition_fulfilled)
            {
                it_instruction = std::find_if(instructions.cbegin(), instructions.cend(), [bb_label = get_conditional_branch_instruction(*it_instruction).get_label()](const auto&t){return instruction_is_basic_block_header(t) && get_basic_block_header_instruction(t).get_label() == bb_label;});
                continue;
            }
        }

        it_instruction = std::next(it_instruction);
    }
    return std::make_pair(instructions, annotation_tracker);
}

std::vector<variant_instruction> make_implict_instructions_explicit(const FunctionMeta& function_meta, const FunctionContent& function_content)
{
    std::set<uint32_t> input_registers;

    uint32_t start_input_registers = VIRTUAL_FIRST_ARGUMENT_REGISTER_NUMBER;
    for (uint32_t input_register : std::views::iota(start_input_registers, start_input_registers + static_cast<uint32_t>(function_meta.m_inputs.m_names.size()))) {
        input_registers.insert(input_register);
    }
    input_registers.insert(VIRTUAL_SP_REGISTER_NUMBER);

    std::vector<variant_instruction> instructions = function_content.m_instructions;
    instructions = add_virtual_instructions(std::move(instructions), function_meta);
    auto [processed_instructions, _ ] = symbolic_execution(instructions, ParsingSymbolicHandler(input_registers, function_content.m_stack, function_meta.m_variables, function_content.m_data, function_meta.m_inputs));
    processed_instructions = remove_virtual_instructions(std::move(processed_instructions));
    return processed_instructions;

}

std::vector<variant_instruction> make_function_move_instructions_explicit(std::vector<variant_instruction>&& instructions)
{

    InstructionFactory instruction_factory;

    auto processed_instructions_view = instructions 
        | std::views::transform([&instruction_factory](const auto& t) {
            if (instruction_is_call_kind(t)) 
            {
                CallInstruction instr = get_call_instruction(t);
                std::vector<variant_operand> instr_parameters = instr.get_parameters();
                std::vector<variant_instruction> new_instructions;
                std::vector<variant_operand> fixed_parameters;
                std::generate_n(std::back_inserter(fixed_parameters), instr_parameters.size(), [](){return RegisterOperand(get_fresh_virtual_register_number());});
                for(const auto& [instr_parameter, fixed_parameter]: std::views::zip(instr_parameters, fixed_parameters))
                {
                    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::FUNC_MOV, std::vector<variant_operand>{fixed_parameter, instr_parameter}));
                }

                std::vector<variant_operand> new_call_operands = {instr.get_name(), instr.get_return()};
                std::copy(fixed_parameters.cbegin(), fixed_parameters.cend(), std::back_inserter(new_call_operands));
                new_instructions.emplace_back(instruction_factory.create(MNEMONIC::CALL, new_call_operands));
                return new_instructions;
            } 
            else 
            {
                return std::vector<variant_instruction>{t};
            }
        })
        | std::views::join; // flatten the 2d vector into a single sequence

    // Materialize the result into a vector
    
    std::vector<variant_instruction> processed_instructions;
    std::ranges::copy(processed_instructions_view, std::back_inserter(processed_instructions));


    return processed_instructions;

}

Function parsing_postprocessing(const FunctionMeta& function_meta, const FunctionContent& function_content)
{
    std::vector<variant_instruction> postprocessed_instructions = function_content.m_instructions;
    postprocessed_instructions = make_jumps_explicit_at_fallthrough(std::move(postprocessed_instructions));
    postprocessed_instructions = make_implict_instructions_explicit(function_meta, FunctionContent(function_content.m_data, function_content.m_stack, postprocessed_instructions));
    postprocessed_instructions = make_function_move_instructions_explicit(std::move(postprocessed_instructions));
    postprocessed_instructions = apply_architectural_constraints(std::move(postprocessed_instructions));
    postprocessed_instructions = canonicalize_instruction_dependencies(std::move(postprocessed_instructions));
    postprocessed_instructions = remove_dead_moves(std::move(postprocessed_instructions));

    return Function(function_meta, FunctionContent(function_content.m_data, function_content.m_stack, postprocessed_instructions));
}

void Function::emit_assembly() const
{
    for(const auto& instruction: this->m_instructions)
    {
        const Metrics metric = std::visit([function_variables = this->m_function_variables, function_data = this->m_data](const auto& concrete_instruction){return Metrics(concrete_instruction.get_mnemonic(), concrete_instruction.get_operands(), function_variables, function_data);}, instruction.m_instruction);
        print_instruction(instruction.m_physical_instruction, metric);
    }
}

void Function::debug_print() const
{
    uint32_t instr_id = 0;
    for(const auto& instruction: this->m_instructions)
    {
        const Metrics metric = Metrics(false, DATA_SIZE::WORD);
        std::cout << instr_id << "/" << instruction.m_instruction_id << " : ";
        print_instruction(instruction.m_instruction, metric);
        instr_id += 2;
    }
}

std::vector<variant_instruction> Function::emit_instructions() const
{
    std::vector<variant_instruction> instructions;
    for(const auto& instruction: this->m_instructions)
    {
        instructions.emplace_back(instruction.m_instruction);
    }
    return instructions;
}

FunctionMeta Function::get_meta() const
{
    return FunctionMeta(ScaConfig{this->m_sca_order, this->m_masking_type}, this->m_description, this->m_inputs, this->m_function_internal_calls, this->m_function_variables);
}




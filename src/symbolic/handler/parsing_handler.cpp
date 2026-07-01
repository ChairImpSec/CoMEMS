#include "../../../inc/symbolic/handler/parsing_handler.hpp"
#include "../../../inc/parser/utils.hpp"
#include "../../../inc/function/utils.hpp"
#include <numeric>

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions([[maybe_unused]]const NilInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions([[maybe_unused]]const ALUOneSrcInstruction& instruction) const
{
    std::vector<variant_instruction> new_instructions;
    
    std::vector<variant_operand> operands = instruction.get_operands();
    variant_operand operand_src1 = operands.at(1);

    if(operand_is_register(operand_src1) && (!this->is_register_defined(get_register_operand(operand_src1).get_data())))
    {
        std::vector<variant_instruction> operand_instructions = this->define_register(operand_src1);
        new_instructions.insert(new_instructions.cend(), operand_instructions.cbegin(), operand_instructions.cend());
    }

    return new_instructions;
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions([[maybe_unused]]const ALUTwoSrcInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions([[maybe_unused]]const BasicBlockHeaderInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions([[maybe_unused]]const CallInstruction& instruction) const
{
    std::vector<variant_instruction> new_instructions;
    
    std::vector<variant_operand> parameters = instruction.get_parameters();
    for(const auto& parameter: parameters)
    {
        if(!operand_is_register(parameter))
        {
            continue;
        }

        if(this->is_register_defined(get_register_operand(parameter).get_data()))
        {
            continue;
        }
        std::vector<variant_instruction> parameter_instructions = define_register(parameter);
        new_instructions.insert(new_instructions.cend(), parameter_instructions.cbegin(), parameter_instructions.cend());
    }
    
    return new_instructions;
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions([[maybe_unused]]const ConditionalBranchInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions([[maybe_unused]]const LoadInstruction& instruction) const
{
    std::vector<variant_instruction> new_instructions;
    std::vector<variant_operand> operands = instruction.get_operands();
    operands.erase(operands.begin()); //remove destination register

    for(const auto& operand: operands)
    {
        if(!operand_is_register(operand))
        {
            continue;
        }

        if(this->is_register_defined(get_register_operand(operand).get_data()))
        {
            continue;
        }

        std::vector<variant_instruction> operand_instructions = define_register(operand);
        new_instructions.insert(new_instructions.cend(), operand_instructions.cbegin(), operand_instructions.cend());
    }

    return new_instructions;
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions([[maybe_unused]]const LoadDataInstruction& instruction) const
{
    return std::vector<variant_instruction>{};

}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions([[maybe_unused]]const ReturnInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions([[maybe_unused]]const StackInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions([[maybe_unused]]const StoreInstruction& instruction) const
{
    std::vector<variant_instruction> new_instructions;
    std::vector<variant_operand> operands = instruction.get_operands();

    for(const auto& operand: operands)
    {
        if(!operand_is_register(operand))
        {
            continue;
        }

        if(this->is_register_defined(get_register_operand(operand).get_data()))
        {
            continue;
        }
        std::vector<variant_instruction> operand_instructions = define_register(operand);
        new_instructions.insert(new_instructions.cend(), operand_instructions.cbegin(), operand_instructions.cend());
    }

    return new_instructions;
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions([[maybe_unused]]const BranchExchangeInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions([[maybe_unused]]const UnconditionalJumpInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions([[maybe_unused]]const VirtualAnnotationInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

ParsingSymbolicHandler ParsingSymbolicHandler::update([[maybe_unused]]const NilInstruction& instruction) const
{
    return *this;
}

ParsingSymbolicHandler ParsingSymbolicHandler::update([[maybe_unused]]const ALUOneSrcInstruction& instruction) const
{
    return ParsingSymbolicHandler{this->collect_defined_registers(instruction.get_operands()), this->m_stack, this->m_variables, this->m_data, this->m_inputs};
}

ParsingSymbolicHandler ParsingSymbolicHandler::update([[maybe_unused]]const ALUTwoSrcInstruction& instruction) const
{
    return ParsingSymbolicHandler{this->collect_defined_registers(instruction.get_operands()), this->m_stack, this->m_variables, this->m_data, this->m_inputs};
}

ParsingSymbolicHandler ParsingSymbolicHandler::update([[maybe_unused]]const BasicBlockHeaderInstruction& instruction) const
{
    std::set<uint32_t> defined_variables = this->m_defined_variables;

    //undefine variables that are arrays with variable indices (otherwise this variable will be used across different basic blocks with same variable indices names and create false result)
    auto defined_variables_views = defined_variables | std::views::filter([function_variables = this->m_variables](const auto& t)
    {
        return (!function_variables.contains_register(t)) || 
                (!gimple_variable_is_array(function_variables.get_name_by_virtual_register(t))) ||
                std::ranges::all_of(get_multiple_string_array_dimensions(get_string_dimensions(function_variables.get_name_by_virtual_register(t))), [](const std::string& gimple_idx){return gimple_variable_is_constant(gimple_idx);});
    });

    return ParsingSymbolicHandler(std::set<uint32_t>(defined_variables_views.begin(), defined_variables_views.end()), this->m_stack, this->m_variables, this->m_data, this->m_inputs);
}

ParsingSymbolicHandler ParsingSymbolicHandler::update([[maybe_unused]]const CallInstruction& instruction) const
{
    std::vector<variant_operand> parameters = instruction.get_parameters();
    return ParsingSymbolicHandler{this->collect_defined_registers(parameters), this->m_stack, this->m_variables, this->m_data, this->m_inputs};
}

ParsingSymbolicHandler ParsingSymbolicHandler::update([[maybe_unused]]const ConditionalBranchInstruction& instruction) const
{
    std::vector<variant_operand> operands_without_label = instruction.get_operands();
    operands_without_label.pop_back();
    return ParsingSymbolicHandler{this->collect_defined_registers(operands_without_label), this->m_stack, this->m_variables, this->m_data, this->m_inputs};
}

ParsingSymbolicHandler ParsingSymbolicHandler::update([[maybe_unused]]const LoadInstruction& instruction) const
{
    return ParsingSymbolicHandler{this->collect_defined_registers(instruction.get_operands()), this->m_stack, this->m_variables, this->m_data, this->m_inputs};
}

ParsingSymbolicHandler ParsingSymbolicHandler::update([[maybe_unused]]const LoadDataInstruction& instruction) const
{
    return *this;
}

ParsingSymbolicHandler ParsingSymbolicHandler::update([[maybe_unused]]const ReturnInstruction& instruction) const
{
    return *this;
}

ParsingSymbolicHandler ParsingSymbolicHandler::update([[maybe_unused]]const StackInstruction& instruction) const
{
    return *this;
}

ParsingSymbolicHandler ParsingSymbolicHandler::update([[maybe_unused]]const StoreInstruction& instruction) const
{
    return ParsingSymbolicHandler{this->collect_defined_registers(instruction.get_operands()), this->m_stack, this->m_variables, this->m_data, this->m_inputs};
}

ParsingSymbolicHandler ParsingSymbolicHandler::update([[maybe_unused]]const BranchExchangeInstruction& instruction) const
{
    return *this;
}

ParsingSymbolicHandler ParsingSymbolicHandler::update([[maybe_unused]]const UnconditionalJumpInstruction& instruction) const
{
    return *this;
}

ParsingSymbolicHandler ParsingSymbolicHandler::update([[maybe_unused]]const VirtualAnnotationInstruction& instruction) const
{
    return *this;
}

bool ParsingSymbolicHandler::is_register_defined(const uint32_t register_number) const
{
    return this->m_defined_variables.contains(register_number);
}

std::vector<variant_instruction> ParsingSymbolicHandler::define_register(const variant_operand& operand) const
{   
    std::vector<variant_instruction> new_instructions;
    assert(operand_is_register(operand));

    std::string variable = this->m_variables.get_name_by_virtual_register(get_register_operand(operand).get_data());

    if(gimple_variable_is_address(variable) && (!gimple_variable_is_array(variable))) //local variable of form: &var
    {

        //we have to check if the variable is already defined, if it is the case and we create the address of a variable we first have to store the variable to the stack and undefine the variable
        std::string plain_variable = variable.substr(1);
        uint32_t plain_variable_register_number = this->m_variables.get_virtual_register_by_name(plain_variable);
        if(this->is_register_defined(plain_variable_register_number))
        {
            std::ranges::copy(this->create_instructions_store_variable_to_stack(operand), std::back_inserter(new_instructions));
        }
        std::ranges::copy(this->create_instructions_variable_address_on_stack(operand), std::back_inserter(new_instructions));

    }
    else if(gimple_variable_is_array(variable) && (gimple_variable_is_address(variable)) && (std::find(this->m_inputs.m_names.cbegin(), this->m_inputs.m_names.cend(), get_substring_between(variable, "&", "[")) != this->m_inputs.m_names.cend())) //input variable of form &input[]
    {
        new_instructions = this->create_instructions_array_address_from_inputs(operand);
    }
    else if(gimple_variable_is_array(variable) && gimple_variable_is_address(variable)) //local variable of form: &var[]
    {

        new_instructions = this->create_instructions_array_address_on_stack(operand);
    }
    else if(gimple_variable_is_array(variable) && this->m_stack.contains(variable.substr(0, variable.find("[")))) //stack variable of form: var[]
    {

    }
    else if(gimple_variable_is_array(variable) && this->m_data.contains(variable.substr(0, variable.find("[")))) //data variable of form: var[]
    {
        new_instructions = this->create_instructions_load_array_from_data_section(operand);
    }
    else if(gimple_variable_is_virtual(variable)) //virtual variable of form: _id[n] where n natural number
    {

        new_instructions = this->create_instructions_load_virtual(operand);
    }
    else //local variable of from: var
    {
        new_instructions = this->create_instructions_load_variable_from_stack(operand);
    }

    return new_instructions;
}

std::vector<variant_operand> ParsingSymbolicHandler::array_string_dimensions_to_operand_dimensions(std::string string_dimensions) const
{
    auto view_dimensions = string_dimensions    | std::views::transform([](const auto& t){return ((t == '[') || (t == ']')) ? ' ' : t;})
                                                | std::views::split(' ')
                                                | std::views::filter([](auto str){ return !str.empty(); })
                                                | std::views::transform([](auto&& sub_view){ return std::string(sub_view.begin(), sub_view.end());})
                                                | std::views::transform([this](const auto& t) -> variant_operand
                                                {
                                                    if(gimple_variable_is_constant(t))
                                                    {
                                                        return ConstOperand(std::stoi(t));
                                                    } 
                                                    else
                                                    { 
                                                        return RegisterOperand(this->m_variables.get_virtual_register_by_name(t));
                                                    }
                                                });

    std::vector<variant_operand> operand_dimensions;
    std::ranges::copy(view_dimensions, std::back_inserter(operand_dimensions));
    return operand_dimensions;
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions_load_virtual([[maybe_unused]]const variant_operand& operand) const
{
    InstructionFactory instruction_factory;

    std::vector<variant_instruction> new_instructions;

    //this assumes format _id[n]
    std::string virtual_array_name = this->m_variables.get_name_by_virtual_register(get_register_operand(operand).get_data());
    std::string base_virtual_array_name = virtual_array_name.substr(0, virtual_array_name.find("["));

    uint32_t virtual_array_register = this->m_variables.get_virtual_register_by_name(virtual_array_name);

    uint32_t base_virtual_array_register = this->m_variables.get_virtual_register_by_name(base_virtual_array_name);

    uint32_t array_element_width = static_cast<uint32_t>(this->m_variables.get_data_size_by_name(base_virtual_array_name));

    std::string string_dimensions = get_string_dimensions(virtual_array_name);
    std::vector<variant_operand> operand_dimensions = this->array_string_dimensions_to_operand_dimensions(string_dimensions);
    
    assert(operand_dimensions.size() == 1);

    //consider element size -> e.g. ->_2[i] where _2 is uint32_t -> i * 4
    variant_operand index_times_element_size = RegisterOperand(get_fresh_virtual_register_number());
    
    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MUL, std::vector<variant_operand>{index_times_element_size, operand_dimensions.at(0), ConstOperand(array_element_width)}));
    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{RegisterOperand(virtual_array_register), RegisterOperand(base_virtual_array_register), index_times_element_size}));

    return new_instructions;
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions_array_address_on_stack(const variant_operand& operand) const
{
    InstructionFactory instruction_factory;

    std::vector<variant_instruction> new_instructions;

    std::string variable = this->m_variables.get_name_by_virtual_register(get_register_operand(operand).get_data());
    std::string base_variable = get_substring_between(variable, "&", "[");

    uint32_t base_stack_address = this->m_stack.get_stack_address_by_name(base_variable);

    //string type dimensions are converted to operand type dimensions
    std::string string_dimensions = get_string_dimensions(variable);
    std::vector<variant_operand> operand_dimensions = this->array_string_dimensions_to_operand_dimensions(string_dimensions);

    //we have to compute the strides. for this we get the dimensions of the array from the stack
    std::vector<uint32_t> array_shape = this->m_stack.get_array_shape_by_name(base_variable);
    std::vector<uint32_t> array_strides(array_shape.size());

    uint32_t stack_element_width = 4;
    std::exclusive_scan(array_shape.rbegin(), array_shape.rend(), array_strides.rbegin(), stack_element_width, std::multiplies<>());

    variant_operand base_stack_register = RegisterOperand(get_fresh_virtual_register_number());
    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{base_stack_register, RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER)}));
    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{base_stack_register, base_stack_register, ConstOperand(base_stack_address)}));

    for (auto [operand_dimension, array_stride] : std::views::zip(operand_dimensions, array_strides)) 
    {
        variant_operand dimension_register = RegisterOperand(get_fresh_virtual_register_number());
        new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MUL, std::vector<variant_operand>{dimension_register, operand_dimension, ConstOperand(array_stride)}));
        new_instructions.emplace_back(instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{base_stack_register, base_stack_register, dimension_register}));
    }

    //the last destination register must be the the operand to define it
    ALUTwoSrcInstruction final_array_address_instruction = get_alutwosrc_instruction(new_instructions.back());
    std::vector<variant_operand> final_array_address_operands = final_array_address_instruction.get_operands();
    final_array_address_operands.erase(final_array_address_operands.begin());
    final_array_address_operands.insert(final_array_address_operands.begin(), operand);

    new_instructions.pop_back();
    new_instructions.emplace_back(instruction_factory.create(final_array_address_instruction.get_mnemonic(), final_array_address_operands));

    return new_instructions;
                                        
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions_array_address_on_data_section(const variant_operand& operand) const
{
    InstructionFactory instruction_factory;

    std::vector<variant_instruction> new_instructions;

    std::string variable = this->m_variables.get_name_by_virtual_register(get_register_operand(operand).get_data());
    std::string base_variable = get_substring_between(variable, "&", "[");

    //string type dimensions are converted to operand type dimensions
    std::string string_dimensions = get_string_dimensions(variable);
    std::vector<variant_operand> operand_dimensions = this->array_string_dimensions_to_operand_dimensions(string_dimensions);

    std::vector<uint32_t> array_shape = {256}; //TODO: make generic
    std::vector<uint32_t> array_strides(array_shape.size());

    uint32_t stack_element_width = static_cast<uint32_t>(this->m_variables.get_data_size_by_name(base_variable));
    std::exclusive_scan(array_shape.rbegin(), array_shape.rend(), array_strides.rbegin(), stack_element_width, std::multiplies<>());

    variant_operand base_stack_register = RegisterOperand(get_fresh_virtual_register_number());
    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::LOAD_DATA, std::vector<variant_operand>{base_stack_register, LabelOperand(base_variable)}));
    
    for (auto [operand_dimension, array_stride] : std::views::zip(operand_dimensions, array_strides)) 
    {
        variant_operand dimension_register = RegisterOperand(get_fresh_virtual_register_number());

        new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MUL, std::vector<variant_operand>{dimension_register, operand_dimension, ConstOperand(array_stride)}));
        new_instructions.emplace_back(instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{base_stack_register, base_stack_register, dimension_register}));
    }

    //the last destination register must be the the operand to define it
    ALUTwoSrcInstruction final_array_address_instruction = get_alutwosrc_instruction(new_instructions.back());
    std::vector<variant_operand> final_array_address_operands = final_array_address_instruction.get_operands();
    final_array_address_operands.erase(final_array_address_operands.begin());
    final_array_address_operands.insert(final_array_address_operands.begin(), operand);

    new_instructions.pop_back();
    new_instructions.emplace_back(instruction_factory.create(final_array_address_instruction.get_mnemonic(), final_array_address_operands));

    return new_instructions;
                                        
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions_variable_address_on_stack(const variant_operand& operand) const
{
    InstructionFactory instruction_factory;

    std::vector<variant_instruction> new_instructions;

    std::string variable = this->m_variables.get_name_by_virtual_register(get_register_operand(operand).get_data());
    variable = variable.substr(1); //remove leading amphersand

    uint32_t stack_address = this->m_stack.get_stack_address_by_name(variable);
    variant_operand stack_offset_register = RegisterOperand(get_fresh_virtual_register_number());
    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{stack_offset_register, ConstOperand(stack_address)}));
    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{operand, RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), stack_offset_register}));

    return new_instructions;
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions_array_address_from_inputs(const variant_operand& operand) const
{
    InstructionFactory instruction_factory;

    std::vector<variant_instruction> new_instructions;

    std::string variable = this->m_variables.get_name_by_virtual_register(get_register_operand(operand).get_data());
    std::string input_name = get_substring_between(variable, "&", "[");

    variable = variable.substr(1); //remove leading amphersand

    std::string string_dimensions = get_string_dimensions(variable);
    std::vector<variant_operand> operand_dimensions = this->array_string_dimensions_to_operand_dimensions(string_dimensions);

    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{operand, RegisterOperand(this->m_variables.get_virtual_register_by_name(input_name)), operand_dimensions.at(0)}));

    return new_instructions;
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions_load_array_from_stack(const variant_operand& operand) const
{
    InstructionFactory instruction_factory;

    std::vector<variant_instruction> new_instructions;
    std::string array = this->m_variables.get_name_by_virtual_register(get_register_operand(operand).get_data());

    std::string array_address = "&" + array;

    if((!this->m_variables.contains_name(array_address)) || (!this->is_register_defined(this->m_variables.get_virtual_register_by_name(array_address))))
    {
        new_instructions = create_instructions_array_address_on_stack(operand);
    }
    else
    {
        uint32_t array_address_register = this->m_variables.get_virtual_register_by_name(array_address);
        new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{operand, RegisterOperand(array_address_register)}));
    }

    return new_instructions;
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions_store_variable_to_stack(const variant_operand& operand) const
{
    InstructionFactory instruction_factory;

    std::vector<variant_instruction> new_instructions;

    std::string variable_address_name = this->m_variables.get_name_by_virtual_register(get_register_operand(operand).get_data());
    std::string variable_name = variable_address_name.substr(1);
    
    uint32_t stack_address;
    if(this->m_stack.contains(variable_name))
    {
        stack_address = this->m_stack.get_stack_address_by_name(variable_name);
    }
    else
    {
        assert(false);
    }

    RegisterOperand register_stack_offset = RegisterOperand(get_fresh_virtual_register_number());
    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{register_stack_offset, RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), ConstOperand(stack_address)}));
    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::STORE, std::vector<variant_operand>{register_stack_offset, RegisterOperand(this->m_variables.get_virtual_register_by_name(variable_name))}));
    
    return new_instructions;
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions_load_array_from_data_section(const variant_operand& operand) const
{
    InstructionFactory instruction_factory;

    std::vector<variant_instruction> new_instructions;
    std::string array = this->m_variables.get_name_by_virtual_register(get_register_operand(operand).get_data());

    std::string array_address = "&" + array;

    if((!this->m_variables.contains_name(array_address)) || (!this->is_register_defined(this->m_variables.get_virtual_register_by_name(array_address))))
    {
        new_instructions = create_instructions_array_address_on_data_section(operand);
    }
    else
    {
        uint32_t array_address_register = this->m_variables.get_virtual_register_by_name(array_address);
        new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{operand, RegisterOperand(array_address_register)}));
    }

    return new_instructions;
}

std::vector<variant_instruction> ParsingSymbolicHandler::create_instructions_load_variable_from_stack(const variant_operand& operand) const
{
    InstructionFactory instruction_factory;

    std::vector<variant_instruction> new_instructions;
    std::string variable = this->m_variables.get_name_by_virtual_register(get_register_operand(operand).get_data());
    uint32_t stack_address = this->m_stack.get_stack_address_by_name(variable);
    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::LOAD, std::vector<variant_operand>{operand, RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), ConstOperand(stack_address)}));

    return new_instructions;
}

std::set<uint32_t> ParsingSymbolicHandler::collect_defined_registers(const std::vector<variant_operand>& operands) const
{
    std::set<uint32_t> newly_defined_registers;

    for(const variant_operand& operand: operands)
    {
        if(operand_is_register(operand))
        {
            newly_defined_registers.insert(get_register_operand(operand).get_data());
        }
    }

    std::set<uint32_t> defined_registers = this->m_defined_variables;
    defined_registers.insert(newly_defined_registers.begin(), newly_defined_registers.end());
    return defined_registers;
}
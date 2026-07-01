#include "../../inc/function/function_subdata_v2.hpp"
#include <stdexcept>
#include "../../inc/function/operand_v2.hpp"
#include "../../inc/function/utils.hpp"
#include "../../inc/parser/utils.hpp"

void FunctionData::add_data(const std::string& name, const std::string& data)
{
    this->m_data_section.insert_or_assign(name, data);
}

bool FunctionData::contains(const std::string& name) const
{
    return this->m_data_section.count(name) != 0;
}




FunctionVariables::FunctionVariables([[maybe_unused]]const std::vector<VariableMeta>& variable_metas, const std::vector<std::vector<std::string>>& operands, const FunctionInputs& function_inputs)
{

    uint32_t virtual_register_of_input = VIRTUAL_FIRST_ARGUMENT_REGISTER_NUMBER;
    uint32_t number_of_function_inputs = function_inputs.m_names.size();
    for(uint32_t input_idx = 0; input_idx < number_of_function_inputs; ++input_idx)
    {
        this->m_gimple_name_to_virtual_register.insert(std::make_pair(function_inputs.m_names.at(input_idx), virtual_register_of_input));
        this->m_virtual_register_to_gimple_name.insert(std::make_pair(virtual_register_of_input, function_inputs.m_names.at(input_idx)));
        virtual_register_of_input += 1;
    }

    this->m_gimple_name_to_virtual_register.insert(std::make_pair("comems_stack_pointer", VIRTUAL_SP_REGISTER_NUMBER));
    this->m_virtual_register_to_gimple_name.insert(std::make_pair(VIRTUAL_SP_REGISTER_NUMBER, "comems_stack_pointer"));

    this->m_gimple_name_to_virtual_register.insert(std::make_pair("comems_frame_pointer", VIRTUAL_R13_REGISTER_NUMBER));
    this->m_virtual_register_to_gimple_name.insert(std::make_pair(VIRTUAL_R13_REGISTER_NUMBER, "comems_frame_pointer"));

    //assign register to operands
    for(const auto& op: operands)
    {
        for(const auto& o: op)
        {
            if(o == "NULL")
            {
                continue;
            }
            if(gimple_variable_is_constant(o))
            {
                continue;
            }
            if(this->contains_name(o))
            {
                continue;
            }

            uint32_t virtual_register = get_fresh_virtual_register_number();
            this->m_gimple_name_to_virtual_register.insert(std::make_pair(o, virtual_register));
            this->m_virtual_register_to_gimple_name.insert(std::make_pair(virtual_register, o));
        }
    }

    for(const auto& variable_meta: variable_metas)
    {
        this->m_gimple_name_to_data_size.insert(std::make_pair(variable_meta.name, variable_meta.data_size));
        this->m_gimple_name_to_signedness.insert(std::make_pair(variable_meta.name, variable_meta.signedness));
    }

}



void FunctionVariables::add_name_to_virtual_register(const std::string& name, const uint32_t virtual_register)
{
    this->m_gimple_name_to_virtual_register.insert(std::make_pair(name, virtual_register));
}

void FunctionVariables::add_virtual_register_to_name(const uint32_t virtual_register, const std::string& name)
{
    this->m_virtual_register_to_gimple_name.insert(std::make_pair(virtual_register, name));
}

void FunctionVariables::add_name_to_data_size(const std::string& name, const DATA_SIZE data_size)
{
    this->m_gimple_name_to_data_size.insert(std::make_pair(name, data_size));
}


uint32_t FunctionVariables::get_virtual_register_by_name(const std::string& name) const
{
    auto it = this->m_gimple_name_to_virtual_register.find(name);
    if(it == this->m_gimple_name_to_virtual_register.end())
    {
        throw std::runtime_error("in get_virtual_register_by_name: can not find variable " + name + " in map");
    }
    return it->second;
}

std::string FunctionVariables::get_name_by_virtual_register(const uint32_t virtual_register) const
{
    auto it = this->m_virtual_register_to_gimple_name.find(virtual_register);
    if(it == this->m_virtual_register_to_gimple_name.end())
    {
        throw std::runtime_error("can not find virtual register " + std::to_string(virtual_register) + " in map");
    }
    return it->second;
}

DATA_SIZE FunctionVariables::get_data_size_by_name(const std::string& name) const
{
    auto it = this->m_gimple_name_to_data_size.find(name);
    if(it == this->m_gimple_name_to_data_size.end())
    {
        throw std::runtime_error("in get_data_size_by_name: can not find variable " + name + " in map");
    }
    return it->second;
}


bool FunctionVariables::contains_name(const std::string& name) const
{
    return this->m_gimple_name_to_virtual_register.contains(name);
}

bool FunctionVariables::contains_register(const uint32_t virtual_register) const
{
    return this->m_virtual_register_to_gimple_name.contains(virtual_register);
}
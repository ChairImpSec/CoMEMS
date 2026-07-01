#include "../../inc/function/function_stack.hpp"
#include "../../inc/parser/utils.hpp"
#include <ranges>

uint32_t Stack::get_stack_size() const
{
    return this->m_stack_size;
}

void Stack::increment_stack_size(uint32_t increment)
{
    this->m_stack_size += increment;
}


void Stack::update_stack(const std::string& name, const std::vector<uint32_t>& dimensions)
{
    std::vector<std::vector<uint32_t>> array_combinations = get_all_combinations_of_array_dimensions(dimensions);

    for(const auto& array_combination: array_combinations)
    {
        this->increment_stack_size(4); //currently each element will be assigned a full word

        uint32_t stack_address = this->get_stack_size();
        std::string stack_name = name;
        for(const auto& array_idx: array_combination)
        {
            stack_name += "[" + std::to_string(array_idx) + "]";            
        }

        this->m_name_to_stack_address.insert_or_assign(stack_name, stack_address);

        if(std::all_of(array_combination.begin(), array_combination.end(), [](const uint32_t& t){return t == 0;})) //we give the plain name without any array indices the same stack address as the first array element, this simplifies later code where we need the base address of the array
        {
            this->m_name_to_stack_address.insert_or_assign(name, stack_address);
        }
    }
}   


void Stack::update_stack(const std::string& name)
{
    this->increment_stack_size(4); //currently each element will be assigned a full word

    uint32_t stack_address = this->get_stack_size();
    std::string stack_name = name.substr(1);
    this->m_name_to_stack_address.insert_or_assign(stack_name, stack_address);
} 

void Stack::update_stack(const uint32_t virtual_register)
{
    this->increment_stack_size(4); //currently each element will be assigned a full word

    uint32_t stack_address = this->get_stack_size();
    this->m_register_to_stack_address.insert_or_assign(virtual_register, stack_address);
} 

void Stack::update_stack(const std::vector<uint32_t>& virtual_registers)
{
    this->increment_stack_size(4); //currently each element will be assigned a full word

    uint32_t stack_address = this->get_stack_size();
    for(const auto& virtual_register: virtual_registers)
    {
        this->m_register_to_stack_address.insert_or_assign(virtual_register, stack_address);
    }
} 

bool Stack::contains(const std::string& name) const
{
    return this->m_name_to_stack_address.count(name) != 0;
}


uint32_t Stack::get_stack_address_by_name(const std::string& name) const
{
    auto it = this->m_name_to_stack_address.find(name);
    if(it == this->m_name_to_stack_address.end())
    {
        throw std::runtime_error("can not find stack address for name: " + name);
    }
    return it->second;
}

uint32_t Stack::get_stack_address_by_register(const uint32_t virtual_register) const
{
    auto it = this->m_register_to_stack_address.find(virtual_register);
    if(it == this->m_register_to_stack_address.end())
    {
        throw std::runtime_error("can not find stack address for register: v" + virtual_register);
    }
    return it->second;
}

std::vector<uint32_t> Stack::get_array_shape_by_name(const std::string& name) const
{
    auto view = this->m_name_to_stack_address | std::views::filter([name](const auto& t){return (t.first.substr(0, t.first.find('[')) == name);});

    auto it_last_array_element = std::ranges::max_element(view, {}, &decltype(this->m_name_to_stack_address)::value_type::second);

    if(it_last_array_element == view.end())
    {
        throw std::runtime_error("can not find highest array element for array " + name);
    }

    std::vector<uint32_t> array_shape = get_multiple_array_dimensions(get_string_dimensions(it_last_array_element->first));
    std::ranges::transform(array_shape, array_shape.begin(), [](uint32_t shape) { return shape + 1; });

    return array_shape;
}


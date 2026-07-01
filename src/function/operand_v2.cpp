#include "../../inc/function/operand_v2.hpp"
#include <iostream>
#include "boost/regex.hpp"

variant_annotation AnnotationOperand::get_data() const
{
    return this->m_annotation;
}

uint32_t BasicBlockHeaderOperand::get_data() const
{
    return this->m_label;
}

int32_t ConstOperand::get_data() const
{
    return this->m_constant;
}

std::string LabelOperand::get_data() const
{
    return this->m_label;
}

std::string NilOperand::get_data() const
{
    return "";
}

uint32_t RegisterOperand::get_data() const
{
    return this->m_register_number;
}

bool operator==(const BasicBlockHeaderOperand& lhs, const BasicBlockHeaderOperand& rhs)
{
    return lhs.get_data() == rhs.get_data();
}

std::ostream& operator<<(std::ostream& os, const variant_annotation& annotation)
{
    annotation_utility::print_variant(annotation); //FIXME: this will always print to cout, this is ok for now but maybe this needs to change at some point
    return os;
}


RegisterOperand get_register_operand(const variant_operand& operand)
{
    return std::get<RegisterOperand>(operand);
}

ConstOperand get_constant_operand(const variant_operand& operand)
{
    return std::get<ConstOperand>(operand);
}

bool operand_is_register(const variant_operand& operand)
{
    return std::holds_alternative<RegisterOperand>(operand);
}

bool operand_is_constant(const variant_operand& operand)
{
    return std::holds_alternative<ConstOperand>(operand);
}

bool operand_is_nil(const variant_operand& operand)
{
    return std::holds_alternative<NilOperand>(operand);
}

bool operator==(const variant_operand& lhs, const variant_operand& rhs)
{
    return std::visit([](auto const& inner_lhs, auto const& inner_rhs) {
        using LHS = std::decay_t<decltype(inner_lhs)>;
        using RHS = std::decay_t<decltype(inner_rhs)>;

        if constexpr (std::is_same_v<LHS, RHS>) {
            return inner_lhs == inner_rhs;   
        } else {
            return false;   
        }
    }, lhs, rhs);
}

void print_operand(const variant_operand& operand)
{
    if(std::holds_alternative<ConstOperand>(operand))
    {
        std::cout << "#";
    }
    else if(std::holds_alternative<RegisterOperand>(operand))
    {
        std::cout << "r";
    }
    else if(std::holds_alternative<BasicBlockHeaderOperand>(operand))
    {
        std::cout << "L";
    }
    std::visit([](auto&& concrete_operand){std::cout << concrete_operand.get_data();}, operand);
}
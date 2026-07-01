#ifndef OPERAND_V2_HPP
#define OPERAND_V2_HPP

#include <stdint.h>
#include <string>
#include <variant>
#include "../annotation_v2/annotation.hpp"

#define VIRTUAL_SP_REGISTER_NUMBER 65
#define VIRTUAL_R13_REGISTER_NUMBER 66
#define VIRTUAL_FREE_SPILL_REGISTER 67
#define VIRTUAL_FIRST_ARGUMENT_REGISTER_NUMBER 10
#define VIRTUAL_LOAD_SHADOW_REGISTER 68
#define VIRTUAL_STORE_SHADOW_REGISTER 69
#define VIRTUAL_LOAD_STORE_SHADOW_REGISTER 70
#define IMM3 8
#define IMM5 32
#define IMM8 256

class AnnotationOperand
{
    public:
        explicit AnnotationOperand(const variant_annotation& annotation): m_annotation(annotation) {}
        explicit AnnotationOperand(variant_annotation&& annotation): m_annotation(annotation) {}
        variant_annotation get_data() const; 
    private:
        variant_annotation m_annotation;
};

class BasicBlockHeaderOperand
{
    public:
        explicit BasicBlockHeaderOperand(uint32_t label): m_label(label) {}
        uint32_t get_data() const;   
    private:
        uint32_t m_label;
};

class ConstOperand
{
    public:
        explicit ConstOperand(int32_t constant): m_constant(constant) {}
        int32_t get_data() const;   

    private:
        int32_t m_constant;
};

class LabelOperand
{
    public:
        explicit LabelOperand(const std::string& label) : m_label(label) {}
        std::string get_data() const;   
    
    private:
        std::string m_label;
};



class NilOperand
{
    public:
        std::string get_data() const;   
    private:
};

class RegisterOperand
{
    public:
        explicit RegisterOperand(const uint32_t register_number) : m_register_number(register_number) {}
        uint32_t get_data() const;       
        bool operator==(RegisterOperand const& other) const {
            return this->m_register_number == other.m_register_number;
        }
    private:
        uint32_t m_register_number;
};

std::ostream& operator<<(std::ostream& os, const variant_annotation& annotation);


using variant_operand = std::variant<NilOperand, AnnotationOperand, BasicBlockHeaderOperand, ConstOperand, LabelOperand, RegisterOperand>;

void print_operand(const variant_operand& operand);

RegisterOperand get_register_operand(const variant_operand& operand);
ConstOperand get_constant_operand(const variant_operand& operand);


bool operand_is_register(const variant_operand& operand);
bool operand_is_constant(const variant_operand& operand);
bool operand_is_nil(const variant_operand& operand);

bool operator==(const variant_operand& lhs, const variant_operand& rhs);

#endif
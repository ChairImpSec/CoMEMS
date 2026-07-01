#ifndef PARSING_HANDLER_HPP
#define PARSING_HANDLER_HPP

#include "../../function/instruction_v2.hpp"
#include <set>
#include "../../annotation_v2/mappings.hpp"
#include "../../function/function_stack.hpp"
#include "../../function/function_subdata_v2.hpp"

class ParsingSymbolicHandler
{
    public:
        explicit ParsingSymbolicHandler(std::set<uint32_t> defined_variables, Stack stack, FunctionVariables variables, FunctionData data, FunctionInputs inputs) : m_defined_variables(defined_variables), m_stack(stack), m_variables(variables), m_data(data), m_inputs(inputs) {}

        std::vector<variant_instruction> create_instructions(const NilInstruction&               instruction) const;
        std::vector<variant_instruction> create_instructions(const ALUOneSrcInstruction&         instruction) const;
        std::vector<variant_instruction> create_instructions(const ALUTwoSrcInstruction&         instruction) const;
        std::vector<variant_instruction> create_instructions(const BasicBlockHeaderInstruction&  instruction) const;
        std::vector<variant_instruction> create_instructions(const CallInstruction&              instruction) const;
        std::vector<variant_instruction> create_instructions(const ConditionalBranchInstruction& instruction) const;
        std::vector<variant_instruction> create_instructions(const LoadInstruction&              instruction) const;
        std::vector<variant_instruction> create_instructions(const LoadDataInstruction&          instruction) const;
        std::vector<variant_instruction> create_instructions(const ReturnInstruction&            instruction) const;
        std::vector<variant_instruction> create_instructions(const StackInstruction&             instruction) const;
        std::vector<variant_instruction> create_instructions(const StoreInstruction&             instruction) const;
        std::vector<variant_instruction> create_instructions(const BranchExchangeInstruction&      instruction) const;
        std::vector<variant_instruction> create_instructions(const UnconditionalJumpInstruction& instruction) const;
        std::vector<variant_instruction> create_instructions(const VirtualAnnotationInstruction& instruction) const;

        ParsingSymbolicHandler update(const BranchExchangeInstruction&      instruction) const;
        ParsingSymbolicHandler update(const NilInstruction&               instruction) const;
        ParsingSymbolicHandler update(const ALUOneSrcInstruction&         instruction) const;
        ParsingSymbolicHandler update(const ALUTwoSrcInstruction&         instruction) const;
        ParsingSymbolicHandler update(const BasicBlockHeaderInstruction&  instruction) const;
        ParsingSymbolicHandler update(const CallInstruction&              instruction) const;
        ParsingSymbolicHandler update(const ConditionalBranchInstruction& instruction) const;
        ParsingSymbolicHandler update(const LoadInstruction&              instruction) const;
        ParsingSymbolicHandler update(const LoadDataInstruction&          instruction) const;
        ParsingSymbolicHandler update(const ReturnInstruction&            instruction) const;
        ParsingSymbolicHandler update(const StackInstruction&             instruction) const;
        ParsingSymbolicHandler update(const StoreInstruction&             instruction) const;
        ParsingSymbolicHandler update(const UnconditionalJumpInstruction& instruction) const;
        ParsingSymbolicHandler update(const VirtualAnnotationInstruction& instruction) const;

    private:

        bool is_register_defined(const uint32_t register_number) const;

        std::vector<variant_instruction> define_register(const variant_operand& operand) const;

        std::vector<variant_instruction> create_instructions_load_virtual(const variant_operand& operand) const;
        std::vector<variant_instruction> create_instructions_load_variable_from_stack(const variant_operand& operand) const;
        std::vector<variant_instruction> create_instructions_load_array_from_stack(const variant_operand& operand) const;
        std::vector<variant_instruction> create_instructions_load_array_from_data_section(const variant_operand& operand) const;
        std::vector<variant_instruction> create_instructions_variable_address_on_stack(const variant_operand& operand) const;
        std::vector<variant_instruction> create_instructions_array_address_on_stack(const variant_operand& operand) const;
        std::vector<variant_instruction> create_instructions_array_address_on_data_section(const variant_operand& operand) const;
        std::vector<variant_instruction> create_instructions_array_address_from_inputs(const variant_operand& operand) const;
        std::vector<variant_instruction> create_instructions_store_variable_to_stack(const variant_operand& operand) const;

        std::vector<variant_operand> array_string_dimensions_to_operand_dimensions(std::string string_dimensions) const;

        std::set<uint32_t> collect_defined_registers(const std::vector<variant_operand>& operands) const;


        std::set<uint32_t> m_defined_variables;
        Stack m_stack;
        FunctionVariables m_variables;
        FunctionData m_data;
        FunctionInputs m_inputs;
};



#endif
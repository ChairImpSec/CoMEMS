#ifndef INSTRUCTION_V2_HPP
#define INSTRUCTION_V2_HPP

#include <variant>
#include <stdint.h>
#include <string>
#include <vector>
#include "operand_v2.hpp"
#include "function_subdata_v2.hpp"




enum class MNEMONIC
{
    NIL,
    ADD,
    AND,
    BB,
    CALL,
    CONSTRUCTOR,
    DATA,
    FUNC_MOV,
    LOAD,
    LOAD_DATA,
    NEG,
    NOT,
    MOV,
    MUL,
    BX,
    JUMP,
    JUMP_EQ,
    JUMP_GE,
    JUMP_GT,
    JUMP_LE,
    JUMP_LT,
    JUMP_NE,
    POP,
    PUSH,
    RET,
    RET_NONE,
    SHIFT_LEFT,
    SHIFT_RIGHT,
    STORE,
    SXT,
    SUB,
    UXT,
    XOR,
    VANNOTATION,
    VINPUTANNOTATION,
    VCALLANNOTATION
};

class Metrics
{
    public:
        explicit Metrics(bool update_flag, DATA_SIZE data_size) : m_update_flag(update_flag), m_data_size(data_size) {}
        Metrics(const MNEMONIC mnemonic, const std::vector<variant_operand>& operands, const FunctionVariables& function_variables, const FunctionData& function_data);

        bool get_update_flag() const { return this->m_update_flag;}
        DATA_SIZE get_data_size() const { return this->m_data_size;}

    private:
        bool m_update_flag;
        DATA_SIZE m_data_size;
};


class NilInstruction
{
    public:
        MNEMONIC get_mnemonic() const;
        std::vector<variant_operand> get_operands() const;
        bool is_dest(const uint32_t virtual_register) const;
};

class ALUOneSrcInstruction
{
    public:
        ALUOneSrcInstruction(const MNEMONIC mnemonic, const RegisterOperand dest, const variant_operand src1);
        MNEMONIC get_mnemonic() const;
        std::vector<variant_operand> get_operands() const;
        bool is_dest(const uint32_t virtual_register) const;
        bool operator==(ALUOneSrcInstruction const& other) const {
            return (this->m_mnemonic == other.m_mnemonic) && (this->m_dest == other.m_dest) && (this->m_src1 == other.m_src1);
        }
    private:
        MNEMONIC m_mnemonic;
        RegisterOperand m_dest;
        variant_operand m_src1;
};

class ALUTwoSrcInstruction
{
    public:
        ALUTwoSrcInstruction(const MNEMONIC mnemonic, const RegisterOperand dest, const variant_operand src1, const variant_operand src2);
        MNEMONIC get_mnemonic() const;
        std::vector<variant_operand> get_operands() const;
        bool is_dest(const uint32_t virtual_register) const;

    private:
        MNEMONIC m_mnemonic;
        RegisterOperand m_dest;
        variant_operand m_src1;
        variant_operand m_src2;

};

class BasicBlockHeaderInstruction
{
    public:
        BasicBlockHeaderInstruction(const uint32_t label);
        BasicBlockHeaderInstruction(const BasicBlockHeaderOperand operand);
        BasicBlockHeaderOperand get_label() const;
        MNEMONIC get_mnemonic() const;
        std::vector<variant_operand> get_operands() const;
        bool is_dest(const uint32_t virtual_register) const;

    private:
        BasicBlockHeaderOperand m_label;
};

class CallInstruction
{
    public:
        CallInstruction(const LabelOperand name, const variant_operand return_value, const std::vector<variant_operand>& parameters);
        MNEMONIC get_mnemonic() const;
        std::vector<variant_operand> get_operands() const;
        std::vector<variant_operand> get_parameters() const;
        LabelOperand get_name() const;
        variant_operand get_return() const;
        bool is_dest(const uint32_t virtual_register) const;

    private:
        LabelOperand m_name;
        variant_operand m_return_value;
        std::vector<variant_operand> m_parameters;
};

class ConditionalBranchInstruction
{
    public:
        ConditionalBranchInstruction(const MNEMONIC mnemonic, const variant_operand src1, const variant_operand src2, const BasicBlockHeaderOperand label);
        MNEMONIC get_mnemonic() const;
        std::vector<variant_operand> get_operands() const;
        BasicBlockHeaderOperand get_label() const;
        bool is_dest(const uint32_t virtual_register) const;

    private:
        MNEMONIC m_mnemonic;
        variant_operand m_src1;
        variant_operand m_src2;
        BasicBlockHeaderOperand m_label;
};

class LoadInstruction
{
    public:
        LoadInstruction(const RegisterOperand dest, const variant_operand addr, const variant_operand offset);
        MNEMONIC get_mnemonic() const;
        std::vector<variant_operand> get_operands() const;
        bool is_dest(const uint32_t virtual_register) const;

    private:
        MNEMONIC m_mnemonic;
        RegisterOperand m_dest;
        variant_operand m_addr;
        variant_operand m_offset;
};

class LoadDataInstruction
{
    public:
        LoadDataInstruction(const RegisterOperand dest, const LabelOperand label);
        MNEMONIC get_mnemonic() const;
        std::vector<variant_operand> get_operands() const;
        bool is_dest(const uint32_t virtual_register) const;

    private:
        MNEMONIC m_mnemonic;
        RegisterOperand m_dest;
        LabelOperand m_label;
};

class StackInstruction
{
    public:
        StackInstruction(const MNEMONIC mnemonic, const std::vector<variant_operand>& registers);
        MNEMONIC get_mnemonic() const;
        std::vector<variant_operand> get_operands() const;
        bool is_dest(const uint32_t virtual_register) const;
    private:
        MNEMONIC m_mnemonic;
        std::vector<variant_operand> m_registers;
};


class StoreInstruction
{
    public:
        StoreInstruction(const RegisterOperand addr, const variant_operand value, const variant_operand offset);
        MNEMONIC get_mnemonic() const;
        std::vector<variant_operand> get_operands() const;
        bool is_dest(const uint32_t virtual_register) const;

    private:
        MNEMONIC m_mnemonic;
        RegisterOperand m_addr;
        variant_operand m_value;
        variant_operand m_offset;

};

class ReturnInstruction
{
    public:
        ReturnInstruction(MNEMONIC mnemonic, const variant_operand return_value);
        MNEMONIC get_mnemonic() const;
        std::vector<variant_operand> get_operands() const;
        bool is_dest(const uint32_t virtual_register) const;

    private:
        MNEMONIC m_mnemonic;
        variant_operand m_return_value;
        
};

class UnconditionalJumpInstruction
{
    public:
        UnconditionalJumpInstruction(const BasicBlockHeaderOperand label);
        MNEMONIC get_mnemonic() const;
        std::vector<variant_operand> get_operands() const;
        BasicBlockHeaderOperand get_label() const;
        bool is_dest(const uint32_t virtual_register) const;

    private:
        BasicBlockHeaderOperand m_label;
};

class VirtualAnnotationInstruction
{
    public:
        VirtualAnnotationInstruction(const MNEMONIC mnemonic, const variant_operand operand, const variant_operand expr);
        MNEMONIC get_mnemonic() const;
        std::vector<variant_operand> get_operands() const;
        bool is_dest(const uint32_t virtual_register) const;

    private:
        MNEMONIC        m_mnemonic;
        variant_operand m_operand;
        variant_operand m_expr;
};

class BranchExchangeInstruction
{
    public:
        BranchExchangeInstruction(const RegisterOperand target);
        MNEMONIC get_mnemonic() const;
        std::vector<variant_operand> get_operands() const;
        bool is_dest(const uint32_t virtual_register) const;

    private:
        RegisterOperand m_target;
};

using variant_instruction = std::variant<NilInstruction, ALUOneSrcInstruction, ALUTwoSrcInstruction, BasicBlockHeaderInstruction, BranchExchangeInstruction, CallInstruction, ConditionalBranchInstruction, LoadInstruction, LoadDataInstruction, ReturnInstruction, StackInstruction, StoreInstruction, UnconditionalJumpInstruction, VirtualAnnotationInstruction>;

class InstructionFactory
{
    public:
        variant_instruction create(const MNEMONIC mnemonic, const std::vector<variant_operand>& operands);
    private:
};

struct FunctionInstruction
{
    explicit FunctionInstruction(const variant_instruction& instruction, const uint32_t instruction_id): m_instruction(instruction), m_instruction_id(instruction_id) {}
    variant_instruction m_instruction;
    uint32_t m_instruction_id;
    variant_instruction m_physical_instruction;
};

bool instruction_is_branch_kind(const variant_instruction& instruction);
bool instruction_is_unconditional_branch(const variant_instruction& instruction);
bool instruction_is_conditional_branch(const variant_instruction& instruction);
bool instruction_is_basic_block_header(const variant_instruction& instruction);
bool instruction_is_alutwosrc_kind(const variant_instruction& instruction);
bool instruction_is_aluonesrc_kind(const variant_instruction& instruction);
bool instruction_is_call_kind(const variant_instruction& instruction);
bool instruction_is_virtual_kind(const variant_instruction& instruction);

std::vector<FunctionInstruction> align_instruction_ids(std::vector<FunctionInstruction>&& instructions);

UnconditionalJumpInstruction get_unconditional_branch_instruction(const variant_instruction& instruction);
ConditionalBranchInstruction get_conditional_branch_instruction(const variant_instruction& instruction);
BasicBlockHeaderInstruction get_basic_block_header_instruction(const variant_instruction& instruction);
ALUTwoSrcInstruction get_alutwosrc_instruction(const variant_instruction& instruction);
ALUOneSrcInstruction get_aluonesrc_instruction(const variant_instruction& instruction);
CallInstruction get_call_instruction(const variant_instruction& instruction);

std::vector<variant_instruction>::const_iterator insert_instruction(std::vector<variant_instruction>& instructions, std::vector<variant_instruction>::const_iterator it_instruction, const variant_instruction&& new_instruction);
std::vector<variant_instruction>::const_iterator insert_instructions(std::vector<variant_instruction>& instructions, std::vector<variant_instruction>::const_iterator it_instruction, const std::vector<variant_instruction>& new_instructions);
std::vector<variant_instruction>::const_iterator erase_instruction(std::vector<variant_instruction>& instructions, std::vector<variant_instruction>::const_iterator it_instruction);

MNEMONIC invert_conditional_branch_mnemonic(const MNEMONIC mnemonic);

void print_mnemonic(const MNEMONIC mnemonic);
void print_instruction(const variant_instruction& instruction, const Metrics& metrics = Metrics(false, DATA_SIZE::WORD));

bool operator==(const variant_instruction& lhs, const variant_instruction& rhs);

#endif
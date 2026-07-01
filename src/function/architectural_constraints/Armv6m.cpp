#include "../../../inc/function/architectural_constraints/Armv6m.hpp"
#include "../../../inc/function/utils.hpp"
#include <cmath>
#include <cassert>

std::vector<variant_instruction> architectural_constraints([[maybe_unused]]const NilInstruction& instruction)
{
    return std::vector<variant_instruction>{};
}


std::vector<uint32_t> divisors_up_to_imm8(uint32_t imm)
{
    std::vector<uint32_t> res;

    for (uint32_t i = 1; i * i <= imm; ++i) {
        if (imm % i == 0) {
            if (i <= 255)
            {
                res.emplace_back(i);
            }

            uint32_t j = imm / i;
            if (j != i && j <= 255)
            {
                res.emplace_back(j);
            }
        }
    }

    return res;
}

std::vector<variant_instruction> architectural_constraints(const ALUOneSrcInstruction& instruction)
{
    std::vector<variant_instruction> new_instructions;

    InstructionFactory instruction_factory;

    std::vector<variant_operand> operands = instruction.get_operands();

    variant_operand operand_dest = operands.at(0);
    variant_operand operand_src1 = operands.at(1);

    switch(instruction.get_mnemonic())
    {
        case MNEMONIC::MOV:
        {

            if(!operand_is_constant(operand_src1))
            {
                break;
            }

            uint32_t constant_src1 = std::abs(get_constant_operand(operand_src1).get_data());

            if(constant_src1 < IMM8)
            {
                break;
            }

            std::vector<uint32_t> divisors = divisors_up_to_imm8(constant_src1);
            std::sort(divisors.begin(), divisors.end());

            auto divisors_power_of_two_view = divisors | std::views::filter([constant_src1](const auto& t)
            {
                uint32_t quotient = constant_src1 / t;
                return (quotient > 0) && ((quotient & (quotient - 1)) == 0);
            });

            variant_operand operand_const_to_reg = RegisterOperand(get_fresh_virtual_register_number());

            if(!divisors_power_of_two_view.empty()) //powers of two
            {
                new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{operand_const_to_reg, ConstOperand(divisors_power_of_two_view.back())}));
                new_instructions.emplace_back(instruction_factory.create(MNEMONIC::SHIFT_LEFT, std::vector<variant_operand>{operand_dest, operand_const_to_reg, ConstOperand(log2(constant_src1/divisors_power_of_two_view.back()))}));
            }
            else if((divisors.size() == 1) && (divisors.back() == 1)) // prime numbers
            {
                new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{operand_const_to_reg, ConstOperand(constant_src1 - 255)}));
                new_instructions.emplace_back(instruction_factory.create(MNEMONIC::ADD, std::vector<variant_operand>{operand_dest, operand_const_to_reg, ConstOperand(255)}));
            }
            else //no powers of two
            {
                new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{operand_const_to_reg, ConstOperand(divisors.back())}));
                new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MUL, std::vector<variant_operand>{operand_dest, operand_const_to_reg, ConstOperand(constant_src1/divisors.back())}));
            }

            break;
        }
        default: break;
    }

    return new_instructions;
}

std::vector<variant_instruction> architectural_constraints(const ALUTwoSrcInstruction& instruction)
{
    std::vector<variant_instruction> new_instructions;

    InstructionFactory instruction_factory;

    std::vector<variant_operand> operands = instruction.get_operands();

    variant_operand operand_dest = operands.at(0);
    variant_operand operand_src1 = operands.at(1);
    variant_operand operand_src2 = operands.at(2);

    switch(instruction.get_mnemonic())
    {
        case MNEMONIC::ADD:
        {

            if(!operand_is_constant(operand_src2))
            {
                break;
            }

            uint32_t constant_src2 = std::abs(get_constant_operand(operand_src2).get_data());

            if(constant_src2 < IMM8)
            {
                break;
            }

            variant_operand operand_const_to_reg = RegisterOperand(get_fresh_virtual_register_number());

            new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{operand_const_to_reg, operand_src2}));
            new_instructions.emplace_back(instruction_factory.create(instruction.get_mnemonic(), std::vector<variant_operand>{operand_dest, operand_src1, operand_const_to_reg}));

            break;
        }
        case MNEMONIC::AND:
        case MNEMONIC::XOR:
        {
            if(!operand_is_constant(operand_src2))
            {
                break;
            }

            variant_operand operand_const_to_reg = RegisterOperand(get_fresh_virtual_register_number());

            new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{operand_const_to_reg, operand_src2}));
            new_instructions.emplace_back(instruction_factory.create(instruction.get_mnemonic(), std::vector<variant_operand>{operand_dest, operand_src1, operand_const_to_reg}));
            break;
        }
        case MNEMONIC::SHIFT_LEFT:
        {
            if(!(operand_is_constant(operand_src2) && operand_is_constant(operand_src1)))
            {
                break;
            }

            int32_t constant_src1 = std::abs(get_constant_operand(operand_src1).get_data());
            int32_t constant_src2 = std::abs(get_constant_operand(operand_src2).get_data());
            int32_t result = constant_src1 << constant_src2;

            new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{operand_dest, ConstOperand(result)}));

            break;
        }
        case MNEMONIC::MUL:
        {
            if((!operand_is_constant(operand_src2)) && (!operand_is_constant(operand_src1)))
            {
                break;
            }

            if(operand_is_constant(operand_src2) && operand_is_constant(operand_src1))
            {
                uint32_t constant_src1 = std::abs(get_constant_operand(operand_src1).get_data());
                uint32_t constant_src2 = std::abs(get_constant_operand(operand_src2).get_data());
                new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{operand_dest, ConstOperand(constant_src1 * constant_src2)}));
            }
            else if(operand_is_constant(operand_src2))
            {
                uint32_t constant_src2 = std::abs(get_constant_operand(operand_src2).get_data());
                variant_operand operand2_const_to_reg = RegisterOperand(get_fresh_virtual_register_number());

                if(constant_src2 == 1)
                {
                    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::SHIFT_LEFT, std::vector<variant_operand>{operand_dest, operand_src1, ConstOperand(0)}));
                }
                else if(is_power_of_two(constant_src2))
                {
                    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::SHIFT_LEFT, std::vector<variant_operand>{operand_dest, operand_src1, ConstOperand(log2(constant_src2))}));
                }
                else
                {   
                    new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{operand2_const_to_reg, operand_src2}));
                    new_instructions.emplace_back(instruction_factory.create(instruction.get_mnemonic(), std::vector<variant_operand>{operand_dest, operand_src1, operand2_const_to_reg}));
                }

            }
            else
            {
                assert(false);
            }



            break;
        }
        default: break;
    }

    return new_instructions;
}

std::vector<variant_instruction> architectural_constraints([[maybe_unused]]const BasicBlockHeaderInstruction& instruction)
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> architectural_constraints([[maybe_unused]]const CallInstruction& instruction)
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> architectural_constraints([[maybe_unused]]const ConditionalBranchInstruction& instruction)
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> architectural_constraints([[maybe_unused]]const LoadInstruction& instruction)
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> architectural_constraints([[maybe_unused]]const LoadDataInstruction& instruction)
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> architectural_constraints([[maybe_unused]]const ReturnInstruction& instruction)
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> architectural_constraints([[maybe_unused]]const StackInstruction& instruction)
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> architectural_constraints([[maybe_unused]]const StoreInstruction& instruction)
{

    std::vector<variant_instruction> new_instructions;

    InstructionFactory instruction_factory;

    std::vector<variant_operand> operands = instruction.get_operands();
    variant_operand operand_addr = operands.at(0);
    variant_operand operand_value = operands.at(1);

    if(operand_is_constant(operand_value))
    {
        variant_operand operand_const_to_reg = RegisterOperand(get_fresh_virtual_register_number());
        new_instructions.emplace_back(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{operand_const_to_reg, operand_value}));
        new_instructions.emplace_back(instruction_factory.create(instruction.get_mnemonic(), std::vector<variant_operand>{operand_addr, operand_const_to_reg}));
    }

    return new_instructions;

}

std::vector<variant_instruction> architectural_constraints([[maybe_unused]]const BranchExchangeInstruction& instruction)
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> architectural_constraints([[maybe_unused]]const UnconditionalJumpInstruction& instruction)
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> architectural_constraints([[maybe_unused]]const VirtualAnnotationInstruction& instruction)
{
    return std::vector<variant_instruction>{};
}



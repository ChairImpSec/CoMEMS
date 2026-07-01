#ifndef CONSTRAINTS_ARMV6_HPP
#define CONSTRAINTS_ARMV6_HPP

#include "../instruction_v2.hpp"

#define NUM_HARD_REGISTERS_ARMV6 8
#define NUM_CALLER_SAFED_REGISTERS 4
#define R0 0
#define R1 1
#define R2 2
#define R3 3
#define R4 4
#define R5 5
#define R6 6
#define R7 7
#define R12 12
#define R13 13
#define R14 14
#define R15 15
#define R16 16
#define R17 17
#define R18 18

std::vector<uint32_t> divisors_up_to_imm8(uint32_t imm);

std::vector<variant_instruction> architectural_constraints(const NilInstruction& instruction);
std::vector<variant_instruction> architectural_constraints(const ALUOneSrcInstruction& instruction);
std::vector<variant_instruction> architectural_constraints(const ALUTwoSrcInstruction& instruction);
std::vector<variant_instruction> architectural_constraints(const BasicBlockHeaderInstruction& instruction);
std::vector<variant_instruction> architectural_constraints(const CallInstruction& instruction);
std::vector<variant_instruction> architectural_constraints(const ConditionalBranchInstruction& instruction);
std::vector<variant_instruction> architectural_constraints(const LoadInstruction& instruction);
std::vector<variant_instruction> architectural_constraints(const LoadDataInstruction& instruction);
std::vector<variant_instruction> architectural_constraints(const ReturnInstruction& instruction);
std::vector<variant_instruction> architectural_constraints(const StackInstruction& instruction);
std::vector<variant_instruction> architectural_constraints(const StoreInstruction& instruction);
std::vector<variant_instruction> architectural_constraints(const BranchExchangeInstruction& instruction);
std::vector<variant_instruction> architectural_constraints(const UnconditionalJumpInstruction& instruction);
std::vector<variant_instruction> architectural_constraints(const VirtualAnnotationInstruction& instruction);


#endif
#ifndef IFA_HANDLER_HPP
#define IFA_HANDLER_HPP

#include "../../function/instruction_v2.hpp"
#include <set>
#include "../../annotation_v2/mappings.hpp"
#include "../../function/function_stack.hpp"
#include "../../function/function_subdata_v2.hpp"

class IfaSymbolicHandler
{
    public:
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


        IfaSymbolicHandler update(const BranchExchangeInstruction&      instruction) const;
        IfaSymbolicHandler update(const NilInstruction&               instruction) const;
        IfaSymbolicHandler update(const ALUOneSrcInstruction&         instruction) const;
        IfaSymbolicHandler update(const ALUTwoSrcInstruction&         instruction) const;
        IfaSymbolicHandler update(const BasicBlockHeaderInstruction&  instruction) const;
        IfaSymbolicHandler update(const CallInstruction&              instruction) const;
        IfaSymbolicHandler update(const ConditionalBranchInstruction& instruction) const;
        IfaSymbolicHandler update(const LoadInstruction&              instruction) const;
        IfaSymbolicHandler update(const LoadDataInstruction&          instruction) const;
        IfaSymbolicHandler update(const ReturnInstruction&            instruction) const;
        IfaSymbolicHandler update(const StackInstruction&             instruction) const;
        IfaSymbolicHandler update(const StoreInstruction&             instruction) const;
        IfaSymbolicHandler update(const UnconditionalJumpInstruction& instruction) const;
        IfaSymbolicHandler update(const VirtualAnnotationInstruction& instruction) const;

    private:

};


#endif
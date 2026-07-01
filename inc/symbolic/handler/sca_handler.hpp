#ifndef SCA_HANDLER_HPP
#define SCA_HANDLER_HPP

#include "../../function/instruction_v2.hpp"
#include "../../register_allocation/live_interval_v2.hpp"

class ScaSymbolicHandler
{
    public:
        explicit ScaSymbolicHandler(const std::vector<LivenessInterval>& intervals) : m_intervals(intervals){}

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

        ScaSymbolicHandler update(const BranchExchangeInstruction&      instruction) const;
        ScaSymbolicHandler update(const NilInstruction&               instruction) const;
        ScaSymbolicHandler update(const ALUOneSrcInstruction&         instruction) const;
        ScaSymbolicHandler update(const ALUTwoSrcInstruction&         instruction) const;
        ScaSymbolicHandler update(const BasicBlockHeaderInstruction&  instruction) const;
        ScaSymbolicHandler update(const CallInstruction&              instruction) const;
        ScaSymbolicHandler update(const ConditionalBranchInstruction& instruction) const;
        ScaSymbolicHandler update(const LoadInstruction&              instruction) const;
        ScaSymbolicHandler update(const LoadDataInstruction&          instruction) const;
        ScaSymbolicHandler update(const ReturnInstruction&            instruction) const;
        ScaSymbolicHandler update(const StackInstruction&             instruction) const;
        ScaSymbolicHandler update(const StoreInstruction&             instruction) const;
        ScaSymbolicHandler update(const UnconditionalJumpInstruction& instruction) const;
        ScaSymbolicHandler update(const VirtualAnnotationInstruction& instruction) const;

    private:
        std::vector<LivenessInterval> m_intervals;
        std::map<uint32_t, std::vector<variant_annotation>> hard_reg_to_annotation;
};



#endif
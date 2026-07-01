#include "../../../inc/symbolic/handler/ifa_handler.hpp"
#include "../../../inc/parser/utils.hpp"
#include "../../../inc/function/utils.hpp"
#include <numeric>

std::vector<variant_instruction> IfaSymbolicHandler::create_instructions([[maybe_unused]]const NilInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> IfaSymbolicHandler::create_instructions([[maybe_unused]]const ALUOneSrcInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> IfaSymbolicHandler::create_instructions([[maybe_unused]]const ALUTwoSrcInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> IfaSymbolicHandler::create_instructions([[maybe_unused]]const BasicBlockHeaderInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> IfaSymbolicHandler::create_instructions([[maybe_unused]]const CallInstruction& instruction) const
{
    return std::vector<variant_instruction>{};

}

std::vector<variant_instruction> IfaSymbolicHandler::create_instructions([[maybe_unused]]const ConditionalBranchInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> IfaSymbolicHandler::create_instructions([[maybe_unused]]const LoadInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> IfaSymbolicHandler::create_instructions([[maybe_unused]]const LoadDataInstruction& instruction) const
{
    return std::vector<variant_instruction>{};

}

std::vector<variant_instruction> IfaSymbolicHandler::create_instructions([[maybe_unused]]const ReturnInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> IfaSymbolicHandler::create_instructions([[maybe_unused]]const StackInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> IfaSymbolicHandler::create_instructions([[maybe_unused]]const StoreInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> IfaSymbolicHandler::create_instructions([[maybe_unused]]const BranchExchangeInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> IfaSymbolicHandler::create_instructions([[maybe_unused]]const UnconditionalJumpInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}

std::vector<variant_instruction> IfaSymbolicHandler::create_instructions([[maybe_unused]]const VirtualAnnotationInstruction& instruction) const
{
    return std::vector<variant_instruction>{};
}


IfaSymbolicHandler IfaSymbolicHandler::update([[maybe_unused]]const NilInstruction& instruction) const
{
    return *this;
}

IfaSymbolicHandler IfaSymbolicHandler::update([[maybe_unused]]const ALUOneSrcInstruction& instruction) const
{
    return *this;
}

IfaSymbolicHandler IfaSymbolicHandler::update([[maybe_unused]]const ALUTwoSrcInstruction& instruction) const
{
    return *this;
}

IfaSymbolicHandler IfaSymbolicHandler::update([[maybe_unused]]const BasicBlockHeaderInstruction& instruction) const
{
    return *this;
}

IfaSymbolicHandler IfaSymbolicHandler::update([[maybe_unused]]const CallInstruction& instruction) const
{
    return *this;
}

IfaSymbolicHandler IfaSymbolicHandler::update([[maybe_unused]]const ConditionalBranchInstruction& instruction) const
{
    return *this;
}

IfaSymbolicHandler IfaSymbolicHandler::update([[maybe_unused]]const LoadInstruction& instruction) const
{
    return *this;
}

IfaSymbolicHandler IfaSymbolicHandler::update([[maybe_unused]]const LoadDataInstruction& instruction) const
{
    return *this;
}

IfaSymbolicHandler IfaSymbolicHandler::update([[maybe_unused]]const ReturnInstruction& instruction) const
{
    return *this;
}

IfaSymbolicHandler IfaSymbolicHandler::update([[maybe_unused]]const StackInstruction& instruction) const
{
    return *this;
}

IfaSymbolicHandler IfaSymbolicHandler::update([[maybe_unused]]const StoreInstruction& instruction) const
{
    return *this;
}

IfaSymbolicHandler IfaSymbolicHandler::update([[maybe_unused]]const BranchExchangeInstruction& instruction) const
{
    return *this;
}

IfaSymbolicHandler IfaSymbolicHandler::update([[maybe_unused]]const UnconditionalJumpInstruction& instruction) const
{
    return *this;
}

IfaSymbolicHandler IfaSymbolicHandler::update([[maybe_unused]]const VirtualAnnotationInstruction& instruction) const
{
    return *this;
}

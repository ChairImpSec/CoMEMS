#ifndef POLY_HANDLER_HPP
#define POLY_HANDLER_HPP

#include "../../function/instruction_v2.hpp"
#include <memory>

//external polymorphism

class SymbolicHandler
{
    private:
    struct SymbolicHandlerConcept
    {
        virtual ~SymbolicHandlerConcept() {}
        virtual std::vector<variant_instruction> create_instructions(const NilInstruction&                 instruction) const = 0;
        virtual std::vector<variant_instruction> create_instructions(const ALUOneSrcInstruction&           instruction) const = 0;
        virtual std::vector<variant_instruction> create_instructions(const ALUTwoSrcInstruction&           instruction) const = 0;
        virtual std::vector<variant_instruction> create_instructions(const BasicBlockHeaderInstruction&    instruction) const = 0;
        virtual std::vector<variant_instruction> create_instructions(const CallInstruction&                instruction) const = 0;
        virtual std::vector<variant_instruction> create_instructions(const ConditionalBranchInstruction&   instruction) const = 0;
        virtual std::vector<variant_instruction> create_instructions(const LoadInstruction&                instruction) const = 0;
        virtual std::vector<variant_instruction> create_instructions(const LoadDataInstruction&            instruction) const = 0;
        virtual std::vector<variant_instruction> create_instructions(const ReturnInstruction&              instruction) const = 0;
        virtual std::vector<variant_instruction> create_instructions(const StackInstruction&               instruction) const = 0;
        virtual std::vector<variant_instruction> create_instructions(const StoreInstruction&               instruction) const = 0;
        virtual std::vector<variant_instruction> create_instructions(const BranchExchangeInstruction&      instruction) const = 0;
        virtual std::vector<variant_instruction> create_instructions(const UnconditionalJumpInstruction&   instruction) const = 0;
        virtual std::vector<variant_instruction> create_instructions(const VirtualAnnotationInstruction&   instruction) const = 0;


        virtual SymbolicHandler update(const BranchExchangeInstruction&      instruction) const = 0;
        virtual SymbolicHandler update(const NilInstruction&                 instruction) const = 0;
        virtual SymbolicHandler update(const ALUOneSrcInstruction&           instruction) const = 0;
        virtual SymbolicHandler update(const ALUTwoSrcInstruction&           instruction) const = 0;
        virtual SymbolicHandler update(const BasicBlockHeaderInstruction&    instruction) const = 0;
        virtual SymbolicHandler update(const CallInstruction&                instruction) const = 0;
        virtual SymbolicHandler update(const ConditionalBranchInstruction&   instruction) const = 0;
        virtual SymbolicHandler update(const LoadInstruction&                instruction) const = 0;
        virtual SymbolicHandler update(const LoadDataInstruction&            instruction) const = 0;
        virtual SymbolicHandler update(const ReturnInstruction&              instruction) const = 0;
        virtual SymbolicHandler update(const StackInstruction&               instruction) const = 0;
        virtual SymbolicHandler update(const StoreInstruction&               instruction) const = 0;
        virtual SymbolicHandler update(const UnconditionalJumpInstruction&   instruction) const = 0;
        virtual SymbolicHandler update(const VirtualAnnotationInstruction&   instruction) const = 0;

        virtual std::unique_ptr<SymbolicHandlerConcept> clone() const = 0;
    };

    template < typename T >
    struct SymbolicHandlerModel: SymbolicHandlerConcept
    {
        SymbolicHandlerModel( T&& value ): object(std::forward<T>(value)) {}

        std::unique_ptr<SymbolicHandlerConcept> clone() const override
        {
            return std::make_unique<SymbolicHandlerModel>(*this);
        }

        std::vector<variant_instruction> create_instructions(const NilInstruction& instruction) const override
        {
            return object.create_instructions(instruction);
        }

        std::vector<variant_instruction> create_instructions(const ALUOneSrcInstruction& instruction) const override
        {
            return object.create_instructions(instruction);
        }

        std::vector<variant_instruction> create_instructions(const ALUTwoSrcInstruction& instruction) const override
        {
            return object.create_instructions(instruction);
        }

        std::vector<variant_instruction> create_instructions(const BasicBlockHeaderInstruction& instruction) const override
        {
            return object.create_instructions(instruction);
        }

        std::vector<variant_instruction> create_instructions(const CallInstruction& instruction) const override
        {
            return object.create_instructions(instruction);
        }

        std::vector<variant_instruction> create_instructions(const ConditionalBranchInstruction& instruction) const override
        {
            return object.create_instructions(instruction);
        }

        std::vector<variant_instruction> create_instructions(const LoadInstruction& instruction) const override
        {
            return object.create_instructions(instruction);
        }

        std::vector<variant_instruction> create_instructions(const LoadDataInstruction& instruction) const override
        {
            return object.create_instructions(instruction);
        }

        std::vector<variant_instruction> create_instructions(const ReturnInstruction& instruction) const override
        {
            return object.create_instructions(instruction);
        }

        std::vector<variant_instruction> create_instructions(const StackInstruction& instruction) const override
        {
            return object.create_instructions(instruction);
        }

        std::vector<variant_instruction> create_instructions(const StoreInstruction& instruction) const override
        {
            return object.create_instructions(instruction);
        }

        std::vector<variant_instruction> create_instructions(const BranchExchangeInstruction& instruction) const override
        {
            return object.create_instructions(instruction);
        }

        std::vector<variant_instruction> create_instructions(const UnconditionalJumpInstruction& instruction) const override
        {
            return object.create_instructions(instruction);
        }

        std::vector<variant_instruction> create_instructions(const VirtualAnnotationInstruction& instruction) const override
        {
            return object.create_instructions(instruction);
        }



        SymbolicHandler update(const BranchExchangeInstruction& instruction) const override
        {
            return object.update(instruction);
        }

        SymbolicHandler update(const NilInstruction& instruction) const override
        {
            return object.update(instruction);
        }

        SymbolicHandler update(const ALUOneSrcInstruction& instruction) const override
        {
            return object.update(instruction);
        }

        SymbolicHandler update(const ALUTwoSrcInstruction& instruction) const override
        {
            return object.update(instruction);
        }

        SymbolicHandler update(const BasicBlockHeaderInstruction& instruction) const override
        {
            return object.update(instruction);
        }

        SymbolicHandler update(const CallInstruction& instruction) const override
        {
            return object.update(instruction);
        }

        SymbolicHandler update(const ConditionalBranchInstruction& instruction) const override
        {
            return object.update(instruction);
        }

        SymbolicHandler update(const LoadInstruction& instruction) const override
        {
            return object.update(instruction);
        }

        SymbolicHandler update(const LoadDataInstruction& instruction) const override
        {
            return object.update(instruction);
        }

        SymbolicHandler update(const ReturnInstruction& instruction) const override
        {
            return object.update(instruction);
        }

        SymbolicHandler update(const StackInstruction& instruction) const override
        {
            return object.update(instruction);
        }

        SymbolicHandler update(const StoreInstruction& instruction) const override
        {
            return object.update(instruction);
        }

        SymbolicHandler update(const UnconditionalJumpInstruction& instruction) const override
        {
            return object.update(instruction);
        }
        SymbolicHandler update(const VirtualAnnotationInstruction& instruction) const override
        {
            return object.update(instruction);
        }


        T object;
    };


    friend std::vector<variant_instruction> create_instructions(const SymbolicHandler& symbolic_handler, const NilInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->create_instructions(instruction);
    }
    friend std::vector<variant_instruction> create_instructions(const SymbolicHandler& symbolic_handler, const ALUOneSrcInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->create_instructions(instruction);
    }
    friend std::vector<variant_instruction> create_instructions(const SymbolicHandler& symbolic_handler, const ALUTwoSrcInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->create_instructions(instruction);
    }
    friend std::vector<variant_instruction> create_instructions(const SymbolicHandler& symbolic_handler, const BasicBlockHeaderInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->create_instructions(instruction);
    }
    friend std::vector<variant_instruction> create_instructions(const SymbolicHandler& symbolic_handler, const CallInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->create_instructions(instruction);
    }
    friend std::vector<variant_instruction> create_instructions(const SymbolicHandler& symbolic_handler, const ConditionalBranchInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->create_instructions(instruction);
    }
    friend std::vector<variant_instruction> create_instructions(const SymbolicHandler& symbolic_handler, const LoadInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->create_instructions(instruction);
    }
    friend std::vector<variant_instruction> create_instructions(const SymbolicHandler& symbolic_handler, const LoadDataInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->create_instructions(instruction);
    }
    friend std::vector<variant_instruction> create_instructions(const SymbolicHandler& symbolic_handler, const ReturnInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->create_instructions(instruction);
    }
    friend std::vector<variant_instruction> create_instructions(const SymbolicHandler& symbolic_handler, const StackInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->create_instructions(instruction);
    }
    friend std::vector<variant_instruction> create_instructions(const SymbolicHandler& symbolic_handler, const StoreInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->create_instructions(instruction);
    }
    friend std::vector<variant_instruction> create_instructions(const SymbolicHandler& symbolic_handler, const BranchExchangeInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->create_instructions(instruction);
    }
    friend std::vector<variant_instruction> create_instructions(const SymbolicHandler& symbolic_handler, const UnconditionalJumpInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->create_instructions(instruction);
    }
    friend std::vector<variant_instruction> create_instructions(const SymbolicHandler& symbolic_handler, const VirtualAnnotationInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->create_instructions(instruction);
    }


    friend SymbolicHandler update(const SymbolicHandler& symbolic_handler, const BranchExchangeInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->update(instruction);
    }
    friend SymbolicHandler update(const SymbolicHandler& symbolic_handler, const NilInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->update(instruction);
    }
    friend SymbolicHandler update(const SymbolicHandler& symbolic_handler, const ALUOneSrcInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->update(instruction);
    }
    friend SymbolicHandler update(const SymbolicHandler& symbolic_handler, const ALUTwoSrcInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->update(instruction);
    }
    friend SymbolicHandler update(const SymbolicHandler& symbolic_handler, const BasicBlockHeaderInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->update(instruction);
    }
    friend SymbolicHandler update(const SymbolicHandler& symbolic_handler, const CallInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->update(instruction);
    }
    friend SymbolicHandler update(const SymbolicHandler& symbolic_handler, const ConditionalBranchInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->update(instruction);
    }
    friend SymbolicHandler update(const SymbolicHandler& symbolic_handler, const LoadInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->update(instruction);
    }
    friend SymbolicHandler update(const SymbolicHandler& symbolic_handler, const LoadDataInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->update(instruction);
    }
    friend SymbolicHandler update(const SymbolicHandler& symbolic_handler, const ReturnInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->update(instruction);
    }
    friend SymbolicHandler update(const SymbolicHandler& symbolic_handler, const StackInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->update(instruction);
    }
    friend SymbolicHandler update(const SymbolicHandler& symbolic_handler, const StoreInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->update(instruction);
    }
    friend SymbolicHandler update(const SymbolicHandler& symbolic_handler, const UnconditionalJumpInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->update(instruction);
    }
    friend SymbolicHandler update(const SymbolicHandler& symbolic_handler, const VirtualAnnotationInstruction& instruction)
    {
        return symbolic_handler.m_pimpl->update(instruction);
    }


    std::unique_ptr<SymbolicHandlerConcept> m_pimpl;

    public:
        template< typename T>
        SymbolicHandler( T const& x): m_pimpl(std::make_unique<SymbolicHandlerModel<T>>(x)) {}
        template< typename T>
        SymbolicHandler( T&& x): m_pimpl(std::make_unique<SymbolicHandlerModel<T>>(std::forward<T>(x))) {}
        SymbolicHandler (SymbolicHandler const& s) : m_pimpl(s.m_pimpl->clone()) {};
        SymbolicHandler& operator=(SymbolicHandler const& s) {this->m_pimpl = s.m_pimpl->clone(); return *this;};
        SymbolicHandler(SymbolicHandler&& s) = default;
        SymbolicHandler& operator=(SymbolicHandler&& s) = default;
};

#endif
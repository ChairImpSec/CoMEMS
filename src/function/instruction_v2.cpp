#include "../../inc/function/instruction_v2.hpp"
#include <cassert>
#include <iostream>

std::vector<FunctionInstruction> align_instruction_ids(std::vector<FunctionInstruction>&& instructions)
{
    uint32_t instr_id = 0;
    for(auto& instruction: instructions)
    {
        instruction.m_instruction_id = instr_id;
        instr_id += 2;
    }
    return std::move(instructions);
}


Metrics::Metrics(const MNEMONIC mnemonic, const std::vector<variant_operand>& operands, const FunctionVariables& function_variables, const FunctionData& function_data)
{
        bool update_flag;
        DATA_SIZE data_size;

        switch(mnemonic)
        {
            case MNEMONIC::LOAD:
            {
                update_flag = false;
                assert(operand_is_register(operands.at(1)));

                std::string addr = function_variables.get_name_by_virtual_register(get_register_operand(operands.at(1)).get_data());
                
                if(function_data.contains(addr.substr(0, addr.find("["))))
                {
                    data_size = function_variables.get_data_size_by_name(addr.substr(0, addr.find("[")));
                }
                else
                {
                    data_size = DATA_SIZE::WORD;
                }

                break;
            }
            case MNEMONIC::UXT:
            case MNEMONIC::SXT:
            {
                data_size = function_variables.get_data_size_by_name(function_variables.get_name_by_virtual_register(get_register_operand(operands.at(1)).get_data()));
                update_flag = false;
                break;
            }
            case MNEMONIC::SUB:
            case MNEMONIC::ADD:
            {
                if(std::find_if(operands.cbegin() + 1, operands.cend(), [](const auto& t){return operand_is_register(t) && (get_register_operand(t).get_data() == VIRTUAL_R13_REGISTER_NUMBER);}) != operands.cend())
                {
                    update_flag = false;
                }
                else
                {
                    update_flag = true;
                }
                data_size = DATA_SIZE::WORD;
                break;
            }
            case MNEMONIC::FUNC_MOV:
            case MNEMONIC::MOV:
            {
                if(std::find_if(operands.cbegin(), operands.cend(), [](const auto& t){return operand_is_register(t) 
                                                                                            && ((get_register_operand(t).get_data() == VIRTUAL_R13_REGISTER_NUMBER) || (get_register_operand(t).get_data() == VIRTUAL_FREE_SPILL_REGISTER));}) != operands.cend())
                {
                    update_flag = false;
                }
                else
                {
                    update_flag = true;
                }
                data_size = DATA_SIZE::WORD;
                break;
            }
            case MNEMONIC::AND:
            case MNEMONIC::XOR:
            case MNEMONIC::SHIFT_LEFT:
            case MNEMONIC::SHIFT_RIGHT:
            case MNEMONIC::MUL:
            case MNEMONIC::NEG:
            case MNEMONIC::NOT:
            {
                update_flag = true;
                data_size = DATA_SIZE::WORD;
                break;
            }
            default:
            {
                update_flag = false;
                data_size = DATA_SIZE::WORD;
            }
        }

        this->m_update_flag = update_flag;
        this->m_data_size = data_size;
}


ALUOneSrcInstruction::ALUOneSrcInstruction(const MNEMONIC mnemonic, const RegisterOperand dest, const variant_operand src1): m_mnemonic(mnemonic), m_dest(dest), m_src1(src1) {}

MNEMONIC ALUOneSrcInstruction::get_mnemonic() const
{
    return this->m_mnemonic;
}

std::vector<variant_operand> ALUOneSrcInstruction::get_operands() const
{
    return std::vector<variant_operand>{this->m_dest, this->m_src1};
}

bool ALUOneSrcInstruction::is_dest(const uint32_t virtual_register) const
{
    return get_register_operand(this->m_dest).get_data() == virtual_register;    
}



ALUTwoSrcInstruction::ALUTwoSrcInstruction(const MNEMONIC mnemonic, const RegisterOperand dest, const variant_operand src1, const variant_operand src2): m_mnemonic(mnemonic), m_dest(dest), m_src1(src1), m_src2(src2) {}

MNEMONIC ALUTwoSrcInstruction::get_mnemonic() const
{
    return this->m_mnemonic;
}

std::vector<variant_operand> ALUTwoSrcInstruction::get_operands() const
{
    return std::vector<variant_operand>{this->m_dest, this->m_src1, this->m_src2};
}

bool ALUTwoSrcInstruction::is_dest(const uint32_t virtual_register) const
{
    return get_register_operand(this->m_dest).get_data() == virtual_register;    
}


BasicBlockHeaderInstruction::BasicBlockHeaderInstruction(const uint32_t label): m_label(BasicBlockHeaderOperand(label)) {}
BasicBlockHeaderInstruction::BasicBlockHeaderInstruction(const BasicBlockHeaderOperand operand): m_label(operand) {}
BasicBlockHeaderOperand BasicBlockHeaderInstruction::get_label() const
{
    return this->m_label;
}

MNEMONIC BasicBlockHeaderInstruction::get_mnemonic() const
{
    return MNEMONIC::BB;
}

std::vector<variant_operand> BasicBlockHeaderInstruction::get_operands() const
{
    return std::vector<variant_operand>{this->m_label};
}


bool BasicBlockHeaderInstruction::is_dest([[maybe_unused]]const uint32_t virtual_register) const
{
    return false;    
}



CallInstruction::CallInstruction(const LabelOperand name, const variant_operand return_value, const std::vector<variant_operand>& parameters) : m_name(name), m_return_value(return_value), m_parameters(parameters) {}

MNEMONIC CallInstruction::get_mnemonic() const
{
    return MNEMONIC::CALL;
}

std::vector<variant_operand> CallInstruction::get_operands() const
{
    return std::vector<variant_operand>{this->m_name};
}

variant_operand CallInstruction::get_return() const
{
    return this->m_return_value;
}

std::vector<variant_operand> CallInstruction::get_parameters() const
{
    return this->m_parameters;
}

LabelOperand CallInstruction::get_name() const
{
    return this->m_name;
}

bool CallInstruction::is_dest([[maybe_unused]]const uint32_t virtual_register) const
{
    return false;    
}


ConditionalBranchInstruction::ConditionalBranchInstruction(const MNEMONIC mnemonic, const variant_operand src1, const variant_operand src2, const BasicBlockHeaderOperand label): m_mnemonic(mnemonic), m_src1(src1), m_src2(src2), m_label(label) {}

MNEMONIC ConditionalBranchInstruction::get_mnemonic() const
{
    return this->m_mnemonic;
}

std::vector<variant_operand> ConditionalBranchInstruction::get_operands() const
{
    return std::vector<variant_operand>{this->m_src1, this->m_src2, this->m_label};
}

BasicBlockHeaderOperand ConditionalBranchInstruction::get_label() const
{
    return this->m_label;
}

bool ConditionalBranchInstruction::is_dest([[maybe_unused]]const uint32_t virtual_register) const
{
    return false;    
}




LoadInstruction::LoadInstruction(const RegisterOperand dest, const variant_operand addr, const variant_operand offset): m_mnemonic(MNEMONIC::LOAD), m_dest(dest), m_addr(addr), m_offset(offset) {}

MNEMONIC LoadInstruction::get_mnemonic() const
{
    return this->m_mnemonic;
}

std::vector<variant_operand> LoadInstruction::get_operands() const
{
    return std::vector<variant_operand>{this->m_dest, this->m_addr, this->m_offset};
}

bool LoadInstruction::is_dest([[maybe_unused]]const uint32_t virtual_register) const
{
    return get_register_operand(this->m_dest).get_data() == virtual_register;    
}



LoadDataInstruction::LoadDataInstruction(const RegisterOperand dest, const LabelOperand label) : m_mnemonic(MNEMONIC::LOAD_DATA), m_dest(dest), m_label(label) {}

MNEMONIC LoadDataInstruction::get_mnemonic() const
{
    return this->m_mnemonic;
}

std::vector<variant_operand> LoadDataInstruction::get_operands() const
{
    return std::vector<variant_operand>{this->m_dest, this->m_label};
}

bool LoadDataInstruction::is_dest([[maybe_unused]]const uint32_t virtual_register) const
{
    return get_register_operand(this->m_dest).get_data() == virtual_register;    
}


MNEMONIC NilInstruction::get_mnemonic() const
{
    return MNEMONIC::NIL;
}

std::vector<variant_operand> NilInstruction::get_operands() const
{
    return std::vector<variant_operand>{};
}

bool NilInstruction::is_dest([[maybe_unused]]const uint32_t virtual_register) const
{
    return false;    
}

StackInstruction::StackInstruction(const MNEMONIC mnemonic, const std::vector<variant_operand>& registers) : m_mnemonic(mnemonic), m_registers(registers) {}

MNEMONIC StackInstruction::get_mnemonic() const
{
    return this->m_mnemonic;
}

std::vector<variant_operand> StackInstruction::get_operands() const
{
    return this->m_registers;
}

bool StackInstruction::is_dest([[maybe_unused]]const uint32_t virtual_register) const
{
    return false;    
}


StoreInstruction::StoreInstruction(const RegisterOperand addr, const variant_operand value, const variant_operand offset) : m_mnemonic(MNEMONIC::STORE), m_addr(addr), m_value(value), m_offset(offset) {}

MNEMONIC StoreInstruction::get_mnemonic() const
{
    return this->m_mnemonic;
}

std::vector<variant_operand> StoreInstruction::get_operands() const
{
    return std::vector<variant_operand>{this->m_addr, this->m_value, this->m_offset};
}

bool StoreInstruction::is_dest([[maybe_unused]]const uint32_t virtual_register) const
{
    return false;    
}


ReturnInstruction::ReturnInstruction(MNEMONIC mnemonic, const variant_operand return_value): m_mnemonic(mnemonic), m_return_value(return_value) {}

MNEMONIC ReturnInstruction::get_mnemonic() const
{
    return this->m_mnemonic;
}

std::vector<variant_operand> ReturnInstruction::get_operands() const
{
    return std::vector<variant_operand>{this->m_return_value};
}

bool ReturnInstruction::is_dest([[maybe_unused]]const uint32_t virtual_register) const
{
    return false;    
}


UnconditionalJumpInstruction::UnconditionalJumpInstruction(const BasicBlockHeaderOperand label) : m_label(label) {}

MNEMONIC UnconditionalJumpInstruction::get_mnemonic() const
{
    return MNEMONIC::JUMP;
}

std::vector<variant_operand> UnconditionalJumpInstruction::get_operands() const
{
    return std::vector<variant_operand>{this->m_label};
}

BasicBlockHeaderOperand UnconditionalJumpInstruction::get_label() const
{
    return this->m_label;
}

bool UnconditionalJumpInstruction::is_dest([[maybe_unused]]const uint32_t virtual_register) const
{
    return false;    
}

VirtualAnnotationInstruction::VirtualAnnotationInstruction(const MNEMONIC mnemonic, const variant_operand operand, const variant_operand expr) : m_mnemonic(mnemonic), m_operand(operand), m_expr(expr)
{

}


MNEMONIC VirtualAnnotationInstruction::get_mnemonic() const
{
    return this->m_mnemonic;
}

std::vector<variant_operand> VirtualAnnotationInstruction::get_operands() const
{
    return std::vector<variant_operand>{this->m_operand, this->m_expr};
}

bool VirtualAnnotationInstruction::is_dest([[maybe_unused]]const uint32_t virtual_register) const
{
    return false;    
}





variant_instruction InstructionFactory::create(const MNEMONIC mnemonic, const std::vector<variant_operand>& operands)
{
    variant_instruction instruction;
    
    switch(mnemonic)
    {
        case MNEMONIC::DATA:
        {

            break;
        }
        case MNEMONIC::CONSTRUCTOR:
        case MNEMONIC::NIL:
        case MNEMONIC::RET_NONE:
        {
            break;
        }
        case MNEMONIC::BB:
        {
            assert(std::holds_alternative<BasicBlockHeaderOperand>(operands.at(0)));
            instruction = BasicBlockHeaderInstruction(std::get<BasicBlockHeaderOperand>(operands.at(0)));
            break;
        }
        case MNEMONIC::CALL:
        {
            assert(std::holds_alternative<LabelOperand>(operands.at(0)));
            instruction = CallInstruction(std::get<LabelOperand>(operands.at(0)), operands.at(1), std::vector<variant_operand>(operands.cbegin() + 2, operands.cend()));
            break;
        }
        case MNEMONIC::NEG:
        case MNEMONIC::NOT:
        case MNEMONIC::MOV:
        case MNEMONIC::FUNC_MOV:
        case MNEMONIC::SXT:
        case MNEMONIC::UXT:
        {
            assert(operands.size() == 2);
            assert(std::holds_alternative<RegisterOperand>(operands.at(0)));
            instruction = ALUOneSrcInstruction(mnemonic, std::get<RegisterOperand>(operands.at(0)), operands.at(1));
            break;
        }
        case MNEMONIC::ADD:
        case MNEMONIC::AND:
        case MNEMONIC::MUL:
        case MNEMONIC::SHIFT_LEFT:
        case MNEMONIC::SHIFT_RIGHT:
        case MNEMONIC::SUB:
        case MNEMONIC::XOR:
        {
            assert(operands.size() == 3);
            assert(std::holds_alternative<RegisterOperand>(operands.at(0)));
            instruction = ALUTwoSrcInstruction(mnemonic, std::get<RegisterOperand>(operands.at(0)), operands.at(1), operands.at(2));
            break;
        }
        case MNEMONIC::LOAD:
        {
            assert(operands.size() <= 3);
            assert(std::holds_alternative<RegisterOperand>(operands.at(0)));
            if(operands.size() == 2)
            {
                instruction = LoadInstruction(std::get<RegisterOperand>(operands.at(0)), operands.at(1), NilOperand());
            }
            else
            {
                instruction = LoadInstruction(std::get<RegisterOperand>(operands.at(0)), operands.at(1), operands.at(2));
            }
            break;
        }
        case MNEMONIC::LOAD_DATA:
        {
            assert(operands.size() == 2);
            assert(std::holds_alternative<RegisterOperand>(operands.at(0)));
            assert(std::holds_alternative<LabelOperand>(operands.at(1)));
            instruction = LoadDataInstruction(std::get<RegisterOperand>(operands.at(0)), std::get<LabelOperand>(operands.at(1)));
            break;
        }
        case MNEMONIC::STORE:
        {
            assert(operands.size() <= 3);
            assert(std::holds_alternative<RegisterOperand>(operands.at(0)));
            if(operands.size() == 2)
            {
                instruction = StoreInstruction(std::get<RegisterOperand>(operands.at(0)), operands.at(1), NilOperand());
            }
            else
            {
                instruction = StoreInstruction(std::get<RegisterOperand>(operands.at(0)), operands.at(1), operands.at(2));
            }
            break;
        }
        case MNEMONIC::RET:
        {
            assert(operands.size() == 1);
            instruction = ReturnInstruction(mnemonic, operands.at(0));
            break;
        }
        case MNEMONIC::JUMP:
        {
            assert(operands.size() == 1);
            assert(std::holds_alternative<BasicBlockHeaderOperand>(operands.at(0)));
            instruction = UnconditionalJumpInstruction(std::get<BasicBlockHeaderOperand>(operands.at(0)));
            break;
        }
        case MNEMONIC::BX:
        {
            assert(operands.size() == 1);
            assert(std::holds_alternative<RegisterOperand>(operands.at(0)));
            instruction = BranchExchangeInstruction(std::get<RegisterOperand>(operands.at(0)));
            break;
        }
        case MNEMONIC::JUMP_EQ:
        case MNEMONIC::JUMP_GE:
        case MNEMONIC::JUMP_GT:
        case MNEMONIC::JUMP_LE:
        case MNEMONIC::JUMP_LT:
        {
            assert(operands.size() == 3);
            assert(std::holds_alternative<BasicBlockHeaderOperand>(operands.at(2)));
            instruction = ConditionalBranchInstruction(mnemonic, operands.at(0), operands.at(1), std::get<BasicBlockHeaderOperand>(operands.at(2)));
            break;
        }
        case MNEMONIC::JUMP_NE:
        {
            assert(operands.size() == 3);
            assert(std::holds_alternative<BasicBlockHeaderOperand>(operands.at(2)));
            instruction = ConditionalBranchInstruction(MNEMONIC::JUMP_EQ, operands.at(0), operands.at(1), std::get<BasicBlockHeaderOperand>(operands.at(2)));
            break;
        }
        case MNEMONIC::PUSH:
        case MNEMONIC::POP:
        {
            std::for_each(operands.cbegin(), operands.cend(), [](const auto& t){assert(std::holds_alternative<RegisterOperand>(t));});   
            instruction = StackInstruction(mnemonic, operands);
            break;
        }
        case MNEMONIC::VANNOTATION:
        {
            assert(operands.size() == 2);
            assert(std::holds_alternative<RegisterOperand>(operands.at(0)));
            assert(std::holds_alternative<AnnotationOperand>(operands.at(1)));
            instruction = VirtualAnnotationInstruction(MNEMONIC::VANNOTATION, operands.at(0), operands.at(1));
            break;
        }
        case MNEMONIC::VINPUTANNOTATION:
        {
            assert(operands.size() == 2);
            assert(std::holds_alternative<RegisterOperand>(operands.at(0)));
            assert(std::holds_alternative<AnnotationOperand>(operands.at(1)));
            instruction = VirtualAnnotationInstruction(MNEMONIC::VINPUTANNOTATION, operands.at(0), operands.at(1));
            break;
        }
        case MNEMONIC::VCALLANNOTATION:
        {
            assert(operands.size() == 2);
            assert(std::holds_alternative<RegisterOperand>(operands.at(0)));
            assert(std::holds_alternative<AnnotationOperand>(operands.at(1)));
            instruction = VirtualAnnotationInstruction(MNEMONIC::VCALLANNOTATION, operands.at(0), operands.at(1));
            break;
        }
    }
    
    return instruction;
}

BranchExchangeInstruction::BranchExchangeInstruction(const RegisterOperand target)
    : m_target(target) {}

MNEMONIC BranchExchangeInstruction::get_mnemonic() const { return MNEMONIC::BX; }

std::vector<variant_operand> BranchExchangeInstruction::get_operands() const { return {m_target}; }

bool BranchExchangeInstruction::is_dest([[maybe_unused]] const uint32_t virtual_register) const { return false; }

bool instruction_is_unconditional_branch(const variant_instruction& instruction)
{
    return std::holds_alternative<UnconditionalJumpInstruction>(instruction);
}

bool instruction_is_conditional_branch(const variant_instruction& instruction)
{
    return std::holds_alternative<ConditionalBranchInstruction>(instruction);
}

bool instruction_is_basic_block_header(const variant_instruction& instruction)
{
    return std::holds_alternative<BasicBlockHeaderInstruction>(instruction);
}

bool instruction_is_branch_kind(const variant_instruction& instruction)
{
    return instruction_is_unconditional_branch(instruction) || instruction_is_conditional_branch(instruction);
}

bool instruction_is_aluonesrc_kind(const variant_instruction& instruction)
{
    return std::holds_alternative<ALUOneSrcInstruction>(instruction);
}

bool instruction_is_alutwosrc_kind(const variant_instruction& instruction)
{
    return std::holds_alternative<ALUTwoSrcInstruction>(instruction);
}

bool instruction_is_call_kind(const variant_instruction& instruction)
{
    return std::holds_alternative<CallInstruction>(instruction);
}


bool instruction_is_virtual_kind(const variant_instruction& instruction)
{
    return std::holds_alternative<VirtualAnnotationInstruction>(instruction);
}



UnconditionalJumpInstruction get_unconditional_branch_instruction(const variant_instruction& instruction)
{
    return std::get<UnconditionalJumpInstruction>(instruction);
}

ConditionalBranchInstruction get_conditional_branch_instruction(const variant_instruction& instruction)
{
    return std::get<ConditionalBranchInstruction>(instruction);
}

ALUTwoSrcInstruction get_alutwosrc_instruction(const variant_instruction& instruction)
{
    return std::get<ALUTwoSrcInstruction>(instruction);
}

ALUOneSrcInstruction get_aluonesrc_instruction(const variant_instruction& instruction)
{
    return std::get<ALUOneSrcInstruction>(instruction);
}



BasicBlockHeaderInstruction get_basic_block_header_instruction(const variant_instruction& instruction)
{
    return std::get<BasicBlockHeaderInstruction>(instruction);
}

CallInstruction get_call_instruction(const variant_instruction& instruction)
{
    return std::get<CallInstruction>(instruction);
}


std::vector<variant_instruction>::const_iterator insert_instruction(std::vector<variant_instruction>& instructions, std::vector<variant_instruction>::const_iterator it_instruction, const variant_instruction&& new_instruction)
{
    return instructions.insert(it_instruction, new_instruction);
}

std::vector<variant_instruction>::const_iterator insert_instructions(std::vector<variant_instruction>& instructions, std::vector<variant_instruction>::const_iterator it_instruction, const std::vector<variant_instruction>& new_instructions)
{
    return instructions.insert(it_instruction, new_instructions.cbegin(), new_instructions.cend());
}

std::vector<variant_instruction>::const_iterator erase_instruction(std::vector<variant_instruction>& instructions, std::vector<variant_instruction>::const_iterator it_instruction)
{
    return instructions.erase(it_instruction);
}

MNEMONIC invert_conditional_branch_mnemonic(const MNEMONIC mnemonic)
{
    switch(mnemonic)
    {
        case MNEMONIC::JUMP_LE : return MNEMONIC::JUMP_GT;
        case MNEMONIC::JUMP_GT : return MNEMONIC::JUMP_LE;
        case MNEMONIC::JUMP_LT : return MNEMONIC::JUMP_GE;
        case MNEMONIC::JUMP_GE : return MNEMONIC::JUMP_LT;
        case MNEMONIC::JUMP_EQ : return MNEMONIC::JUMP_NE;
        case MNEMONIC::JUMP_NE : return MNEMONIC::JUMP_EQ;
        default: assert(false);
    }
}


bool operator==(const variant_instruction& lhs, const variant_instruction& rhs)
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



void print_instruction(const variant_instruction& instruction, [[maybe_unused]] const Metrics& metrics)
{

    auto print_data_size = [](const DATA_SIZE data_size){
        switch(data_size)
        {
            case DATA_SIZE::WORD:
            {
                break;
            }
            case DATA_SIZE::HALFWORD:
            {
                std::cout << "h";
                break;
            }
            case DATA_SIZE::BYTE:
            {
                std::cout << "b";
                break; 
            }
        }    
    };

    auto print_update_flag = [](const bool update_flag){
        if(update_flag)
        {
            std::cout << "s";
        }
    };

    std::visit([print_data_size, print_update_flag, metrics](auto&& concrete_instruction){

        std::vector<variant_operand> operands = concrete_instruction.get_operands();

        switch(concrete_instruction.get_mnemonic())
        {
            case MNEMONIC::CONSTRUCTOR:
            case MNEMONIC::DATA:
            case MNEMONIC::VANNOTATION:
            case MNEMONIC::VCALLANNOTATION:
            case MNEMONIC::VINPUTANNOTATION:
            case MNEMONIC::NIL:
            {
                print_mnemonic(concrete_instruction.get_mnemonic());
                print_data_size(metrics.get_data_size());
                print_update_flag(metrics.get_update_flag());
                std::cout << " ";
                for(auto it = operands.cbegin(); it != operands.cend(); it = std::next(it))
                {
                    print_operand(*it);
                    if(std::next(it) != operands.cend())
                    {
                        std::cout << ", ";
                    }
                }
                break;
            }
            case MNEMONIC::BB:
            {
                std::cout << ".";
                for(auto it = operands.cbegin(); it != operands.cend(); it = std::next(it))
                {
                    print_operand(*it);
                    if(std::next(it) != operands.cend())
                    {
                        std::cout << ", ";
                    }
                }
                std::cout << ":";
                break;
            }
            case MNEMONIC::CALL:
            case MNEMONIC::FUNC_MOV:
            case MNEMONIC::MOV:
            case MNEMONIC::NEG:
            case MNEMONIC::NOT:
            case MNEMONIC::RET:
            case MNEMONIC::RET_NONE:
            case MNEMONIC::ADD:
            case MNEMONIC::AND:
            case MNEMONIC::MUL:
            case MNEMONIC::SHIFT_LEFT:
            case MNEMONIC::SHIFT_RIGHT:
            case MNEMONIC::SUB:
            case MNEMONIC::SXT:
            case MNEMONIC::UXT:
            case MNEMONIC::XOR:
            {
                print_mnemonic(concrete_instruction.get_mnemonic());
                print_data_size(metrics.get_data_size());
                print_update_flag(metrics.get_update_flag());
                std::cout << " ";
                for(auto it = operands.cbegin(); it != operands.cend(); it = std::next(it))
                {
                    print_operand(*it);
                    if(std::next(it) != operands.cend())
                    {
                        std::cout << ", ";
                    }
                }
                break;
            }
            case MNEMONIC::BX:
            {
                std::cout << "bx ";
                print_operand(operands.at(0));
                break;
            }
            case MNEMONIC::JUMP_EQ:
            case MNEMONIC::JUMP_GE:
            case MNEMONIC::JUMP_GT:
            case MNEMONIC::JUMP_LE:
            case MNEMONIC::JUMP_LT:
            case MNEMONIC::JUMP_NE:
            {
                std::cout << "cmp ";
                print_operand(operands.at(0));
                std::cout << ", ";
                print_operand(operands.at(1));
                std::cout << std::endl;
                print_mnemonic(concrete_instruction.get_mnemonic());
                print_data_size(metrics.get_data_size());
                print_update_flag(metrics.get_update_flag());
                std::cout << " .";
                print_operand(operands.at(2));

                break;
            }
            case MNEMONIC::JUMP:
            {
                print_mnemonic(concrete_instruction.get_mnemonic());
                print_data_size(metrics.get_data_size());
                print_update_flag(metrics.get_update_flag());
                std::cout << " .";
                print_operand(operands.at(0));

                break;
            }
            case MNEMONIC::STORE:
            {
                print_mnemonic(concrete_instruction.get_mnemonic());
                print_data_size(metrics.get_data_size());
                print_update_flag(metrics.get_update_flag());
                std::cout << " ";
                print_operand(operands.at(1));
                std::cout << ", [";
                print_operand(operands.at(0));
                if(!operand_is_nil(operands.at(2)))
                {
                    std::cout << ", ";
                    print_operand(operands.at(2));
                }
                std::cout << "]";
                break;
            }
            case MNEMONIC::LOAD:
            {
                print_mnemonic(concrete_instruction.get_mnemonic());
                print_data_size(metrics.get_data_size());
                print_update_flag(metrics.get_update_flag());
                std::cout << " ";
                print_operand(operands.at(0));
                std::cout << ", [";
                print_operand(operands.at(1));
                if(!operand_is_nil(operands.at(2)))
                {
                    std::cout << ", ";
                    print_operand(operands.at(2));
                }
                std::cout << "]";
                break;
            }
            case MNEMONIC::LOAD_DATA:
            {
                print_mnemonic(concrete_instruction.get_mnemonic());
                print_data_size(metrics.get_data_size());
                print_update_flag(metrics.get_update_flag());
                std::cout << " ";
                print_operand(operands.at(0));
                std::cout << ", =";
                print_operand(operands.at(1));
                break;
            }
            case MNEMONIC::POP:
            case MNEMONIC::PUSH:
            {
                print_mnemonic(concrete_instruction.get_mnemonic());
                print_data_size(metrics.get_data_size());
                print_update_flag(metrics.get_update_flag());
                std::cout << " {";
                for(auto it = operands.cbegin(); it != operands.cend(); it = std::next(it))
                {
                    print_operand(*it);
                    if(std::next(it) != operands.cend())
                    {
                        std::cout << ", ";
                    }
                }
                std::cout << "}";
            }
        }

        std::cout << std::endl;
    }, instruction);

}

void print_mnemonic(const MNEMONIC mnemonic)
{
    switch(mnemonic)
    {
        case MNEMONIC::NIL:
        {
            std::cout << "NIL";
            break;
        }
        case MNEMONIC::ADD:
        {
            std::cout << "add";
            break;
        }
        case MNEMONIC::AND:
        {
            std::cout << "and";
            break;
        }
        case MNEMONIC::BB:
        {
            std::cout << "";
            break;
        }
        case MNEMONIC::CALL:
        {
            std::cout << "bl";
            break;
        }
        case MNEMONIC::CONSTRUCTOR:
        {
            std::cout << " ";
            break;
        }
        case MNEMONIC::DATA:
        {
            std::cout << "data";
            break;
        }
        case MNEMONIC::FUNC_MOV:
        {
            std::cout << "mov";
            break;
        }
        case MNEMONIC::LOAD:
        {
            std::cout << "ldr";
            break;
        }
        case MNEMONIC::LOAD_DATA:
        {
            std::cout << "ldr";
            break;
        }
        case MNEMONIC::NEG:
        {
            std::cout << "neg";
            break;
        }
        case MNEMONIC::NOT:
        {
            std::cout << "mvn";
            break;
        }
        case MNEMONIC::MOV:
        {
            std::cout << "mov";
            break;
        }
        case MNEMONIC::MUL:
        {
            std::cout << "mul";
            break;
        }
        case MNEMONIC::BX:
        {
            std::cout << "bx";
            break;
        }
        case MNEMONIC::JUMP:
        {
            std::cout << "b";
            break;
        }
        case MNEMONIC::JUMP_EQ:
        {
            std::cout << "beq";
            break;
        }
        case MNEMONIC::JUMP_GE:
        {
            std::cout << "bge";
            break;
        }
        case MNEMONIC::JUMP_GT:
        {
            std::cout << "bgt";
            break;
        }
        case MNEMONIC::JUMP_LE:
        {
            std::cout << "ble";
            break;
        }
        case MNEMONIC::JUMP_LT:
        {
            std::cout << "blt";
            break;
        }
        case MNEMONIC::JUMP_NE:
        {
            std::cout << "bne";
            break;
        }
        case MNEMONIC::POP:
        {
            std::cout << "pop";
            break;
        }
        case MNEMONIC::PUSH:
        {
            std::cout << "push";
            break;
        }
        case MNEMONIC::RET:
        {
            std::cout << "mov";
            break;
        }
        case MNEMONIC::RET_NONE:
        {
            std::cout << "NIL";
            break;
        }
        case MNEMONIC::SHIFT_LEFT:
        {
            std::cout << "lsl";
            break;
        }
        case MNEMONIC::SHIFT_RIGHT:
        {
            std::cout << "lsr";
            break;
        }
        case MNEMONIC::STORE:
        {
            std::cout << "str";
            break;
        }
        case MNEMONIC::SUB:
        {
            std::cout << "sub";
            break;
        }
        case MNEMONIC::SXT:
        {
            std::cout << "sxt";
            break;
        }
        case MNEMONIC::UXT:
        {
            std::cout << "uxt";
            break;
        }
        case MNEMONIC::XOR:
        {
            std::cout << "eor";
            break;
        }
        case MNEMONIC::VCALLANNOTATION:
        case MNEMONIC::VINPUTANNOTATION:
        case MNEMONIC::VANNOTATION:
        {
            std::cout << "vann";
            break;
        }        
    }
}
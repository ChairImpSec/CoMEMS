#include "../../inc/parser/gimple_parser.hpp"
#include "../../inc/parser/utils.hpp"
#include "../../inc/function/utils.hpp"
#include <ranges>
#include <numeric>


std::string sanitize_operand(const std::string& operand, const std::vector<VariableMeta>& variable_metas);


enum class GIMPLE_KIND
{
    GIMPLE_ASSIGN,
    GIMPLE_BB,
    GIMPLE_CALL,
    GIMPLE_CONDITIONAL_JUMP,
    GIMPLE_PHI,
    GIMPLE_RETURN,
    GIMPLE_UNCONDITIONAL_JUMP
};

bool gimple_comment(const std::string& line)
{
    return line.substr(0,2) == ";;";
}

bool gimple_empty(const std::string& line)
{
    return line.length() == 0;
}

bool gimple_is_end_of_function(const std::string& line)
{
    return (line.size() == 1) && (line.at(0) == '}');
}

std::string get_gimple_line(std::ifstream& gimple_file)
{
    std::string line;

    std::getline(gimple_file, line);
    return line;
}

void create_gimple_file(const ParserConfig config)
{
	std::string command = config.m_compiler_name + " -fdump-tree-ssa-raw " + config.m_source_file_path + config.m_source_file_name + " -dumpdir " + config.m_source_file_path;
	if (std::filesystem::exists(config.m_source_file_path)) {
		std::ignore = std::system(command.c_str());
	}
    else
    {
        throw std::runtime_error("file does not exist");
    } 
}


void move_gimple_file_to_function_body(std::ifstream& gimple_file)
{
    while(true)
    {
        std::string line = get_gimple_line(gimple_file);
        if((!gimple_empty(line)) && (!gimple_comment(line)))
        {
            break;
        }
    }

    std::ignore = get_gimple_line(gimple_file); //ignore function header
}

GIMPLE_KIND decode_gimple_kind(const std::string& gimple_instruction)
{
    std::string gimple_kind = gimple_instruction.substr(0, gimple_instruction.find(" "));
    GIMPLE_KIND kind;
    if(gimple_kind == "gimple_assign")
    {
        kind = GIMPLE_KIND::GIMPLE_ASSIGN;
    }
    else if(gimple_kind == "<bb")
    {
        kind = GIMPLE_KIND::GIMPLE_BB;
    }
    else if(gimple_kind == "gimple_call")
    {
        kind = GIMPLE_KIND::GIMPLE_CALL;
    }
    else if(gimple_kind == "gimple_cond")
    {
        kind = GIMPLE_KIND::GIMPLE_CONDITIONAL_JUMP;
    }
    else if(gimple_kind == "#")
    {
        kind = GIMPLE_KIND::GIMPLE_PHI;
    }
    else if(gimple_kind == "gimple_return")
    {
        kind = GIMPLE_KIND::GIMPLE_RETURN;
    }
    else if(gimple_kind == "goto")
    {
        kind = GIMPLE_KIND::GIMPLE_UNCONDITIONAL_JUMP;
    }
    else
    {
        assert(false);
    }

    return kind;
}


std::tuple<DATA_SIZE, SIGNEDNESS> get_data_size_and_signedness(const std::string& expr)
{
    if(expr == "unsigned int"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "unsigned char"){
        return std::make_tuple(DATA_SIZE::BYTE, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "unsigned short"){
        return std::make_tuple(DATA_SIZE::HALFWORD, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "unsigned short int"){
        return std::make_tuple(DATA_SIZE::HALFWORD, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "unsigned"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "unsigned int"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "unsigned long int"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "long unsigned int"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "unsigned long"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "unsigned long long"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "unsigned long long int"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "uint8_t"){
        return std::make_tuple(DATA_SIZE::BYTE, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "uint16_t"){
        return std::make_tuple(DATA_SIZE::HALFWORD, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "uint32_t"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "uint64_t"){
        throw std::runtime_error("in parse_expr_size: can currently only handle datatypes from 1 byte to 4 byte");
    }
    else if(expr == "size_t"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "sizetype"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::UNSIGNED);
    }
    else if(expr == "signed char"){
        return std::make_tuple(DATA_SIZE::BYTE, SIGNEDNESS::SIGNED);
    }
    else if(expr == "short"){
        return std::make_tuple(DATA_SIZE::HALFWORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "short int"){
        return std::make_tuple(DATA_SIZE::HALFWORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "signed short"){
        return std::make_tuple(DATA_SIZE::HALFWORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "signed short int"){
        return std::make_tuple(DATA_SIZE::HALFWORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "int"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "signed"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "signed int"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "long"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "long int"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "signed long"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "signed long int"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "long long"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "long long int"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "signed long long"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "signed long long int"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "int8_t"){
        return std::make_tuple(DATA_SIZE::BYTE, SIGNEDNESS::SIGNED);
    }
    else if(expr == "int16_t"){
        return std::make_tuple(DATA_SIZE::HALFWORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "int32_t"){
        return std::make_tuple(DATA_SIZE::WORD, SIGNEDNESS::SIGNED);
    }
    else if(expr == "int64_t"){
        throw std::runtime_error("in parse_data_type_size: can currently only handle datatypes from 1 byte to 4 byte");
    }
    else{
        throw std::runtime_error("can not identify data type size for: " + expr + ".");
    }
}


MNEMONIC get_mnemonic(const std::vector<std::string>& gimple_exprs)
{
    MNEMONIC mnemonic = MNEMONIC::NIL;
    if(gimple_exprs.at(0) == "pointer_plus_expr")
    {
        mnemonic = MNEMONIC::ADD;
    }
    else if(gimple_exprs.at(0) == "mult_expr")
    {
        mnemonic = MNEMONIC::MUL;
    }
    else if(gimple_exprs.at(0) == "bit_xor_expr")
    {
        mnemonic = MNEMONIC::XOR;
    }
    else if(gimple_exprs.at(0) == "plus_expr")
    {
        mnemonic = MNEMONIC::ADD;
    }
    else if(gimple_exprs.at(0) == "bit_and_expr")
    {
        mnemonic = MNEMONIC::AND;
    }
    else if(gimple_exprs.at(0) == "constructor")
    {
        mnemonic = MNEMONIC::CONSTRUCTOR;
    }
    else if(gimple_exprs.at(0) == "array_ref")
    {
        mnemonic = MNEMONIC::LOAD;
    }
    else if(gimple_exprs.at(0) == "mem_ref")
    {
        mnemonic = MNEMONIC::LOAD;
    }
    else if(gimple_exprs.at(0) == "bit_not_expr")
    {
        mnemonic = MNEMONIC::NOT;
    }
    else if((gimple_exprs.at(0) == "integer_cst") && (gimple_variable_is_array(gimple_exprs.at(1))))
    {
        mnemonic = MNEMONIC::STORE;
    }
    else if((gimple_exprs.at(0) == "integer_cst"))
    {
        mnemonic = MNEMONIC::MOV;
    }
    else if(gimple_exprs.at(0) == "string_cst")
    {
        mnemonic = MNEMONIC::DATA;
    }
    else if(gimple_exprs.at(0) == "addr_expr")
    {
        mnemonic = MNEMONIC::MOV;
    }
    else if((gimple_exprs.at(0) == "ssa_name") && (gimple_variable_is_pointer(gimple_exprs.at(1))))
    {
        mnemonic = MNEMONIC::STORE;
    }
    else if((gimple_exprs.at(0) == "ssa_name") && (gimple_variable_is_array(gimple_exprs.at(1))))
    {
        mnemonic = MNEMONIC::STORE;
    }
    else if((gimple_exprs.at(0) == "ssa_name"))
    {
        mnemonic = MNEMONIC::MOV;
    }
    else if(gimple_exprs.at(0) == "var_decl")
    {
        mnemonic = MNEMONIC::MOV;
    }
    else if(gimple_exprs.at(0) == "eq_expr")
    {
        mnemonic = MNEMONIC::JUMP_EQ;
    }
    else if(gimple_exprs.at(0) == "le_expr")
    {
        mnemonic = MNEMONIC::JUMP_LE;
    }
    else if(gimple_exprs.at(0) == "ne_expr")
    {
        mnemonic = MNEMONIC::JUMP_NE;
    }
    else if(gimple_exprs.at(0) == "lshift_expr")
    {
        mnemonic = MNEMONIC::SHIFT_LEFT;
    }
    else if(gimple_exprs.at(0) == "rshift_expr")
    {
        mnemonic = MNEMONIC::SHIFT_RIGHT;
    }
    else if(gimple_exprs.at(0) == "nop_expr")
    {
        mnemonic = MNEMONIC::MOV;
    }
    else if(gimple_exprs.at(0) == "negate_expr")
    {
        mnemonic = MNEMONIC::NEG;
    }
    else if(gimple_exprs.at(0) == "minus_expr")
    {
        mnemonic = MNEMONIC::SUB;
    }
    else
    {
        assert(false);
    }

    return mnemonic;
}


variant_operand create_operand(const std::string& expr, const FunctionVariables& function_variables)
{
    variant_operand operand;
    if(expr == "NULL")
    {
        operand = NilOperand();
    }
    else if(gimple_variable_is_constant(expr))
    {
        operand = ConstOperand(std::stoi(expr));
    }
    else
    {
        operand = RegisterOperand(function_variables.get_virtual_register_by_name(expr));
    }
    

    return operand;
}



std::vector<variant_operand> create_operands(const MNEMONIC mnemonic, const std::vector<std::string>& gimple_operands, const FunctionVariables& function_variables)
{

    std::vector<variant_operand> operands;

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
        case MNEMONIC::CALL:
        {
            operands.emplace_back(LabelOperand(gimple_operands.at(0)));

            std::transform(gimple_operands.cbegin() + 1, gimple_operands.cend(), std::back_inserter(operands), [function_variables](const auto& t){return create_operand(t, function_variables);});
            break;
        }
        case MNEMONIC::BB:
        {
            operands.emplace_back(BasicBlockHeaderOperand(std::stoi(gimple_operands.at(0))));
            break;
        }
        case MNEMONIC::LOAD_DATA:
        {
            operands.emplace_back(create_operand(gimple_operands.at(0), function_variables));
            operands.emplace_back(LabelOperand(gimple_operands.at(1)));
            break;
        }
        case MNEMONIC::JUMP:
        {
            operands.emplace_back(BasicBlockHeaderOperand(std::stoi(gimple_operands.at(0))));
            break;
        }
        case MNEMONIC::JUMP_EQ:
        case MNEMONIC::JUMP_GE:
        case MNEMONIC::JUMP_GT:
        case MNEMONIC::JUMP_LE:
        case MNEMONIC::JUMP_LT:
        {
            std::transform(gimple_operands.cbegin(), gimple_operands.cbegin() + 2, std::back_inserter(operands), [function_variables](const auto& t){return create_operand(t, function_variables);});
            operands.emplace_back(BasicBlockHeaderOperand(std::stoi(gimple_operands.at(2))));
            break;
        }
        case MNEMONIC::JUMP_NE:
        {
            std::transform(gimple_operands.cbegin(), gimple_operands.cbegin() + 2, std::back_inserter(operands), [function_variables](const auto& t){return create_operand(t, function_variables);});
            operands.emplace_back(BasicBlockHeaderOperand(std::stoi(gimple_operands.at(3))));
            break;
        }
        case MNEMONIC::ADD:
        case MNEMONIC::AND:
        case MNEMONIC::FUNC_MOV:
        case MNEMONIC::LOAD:
        case MNEMONIC::NEG:
        case MNEMONIC::NOT:
        case MNEMONIC::MOV:
        case MNEMONIC::MUL:
        case MNEMONIC::RET:
        case MNEMONIC::SHIFT_LEFT:
        case MNEMONIC::SHIFT_RIGHT:
        case MNEMONIC::STORE:
        case MNEMONIC::SUB:
        case MNEMONIC::SXT:
        case MNEMONIC::UXT:
        case MNEMONIC::XOR:
        {
            std::transform(gimple_operands.cbegin(), gimple_operands.cend(), std::back_inserter(operands), [function_variables](const auto& t){return create_operand(t, function_variables);});
            break;
        }
        case MNEMONIC::POP:
        case MNEMONIC::PUSH:
        {
            break;
        }
        case MNEMONIC::VCALLANNOTATION:
        case MNEMONIC::VINPUTANNOTATION:
        case MNEMONIC::VANNOTATION:
        case MNEMONIC::BX:
        {
            break;
        }
    }


    return operands;

}


std::vector<std::vector<variant_operand>> create_instruction_operands(const std::vector<MNEMONIC>& mnemonics, const std::vector<std::vector<std::string>>& gimple_operands, const FunctionVariables& function_variables)
{
    std::vector<std::vector<variant_operand>> instruction_operands;
    for (const auto& [mnemonic, curr_operands] : std::views::zip(mnemonics, gimple_operands)) 
    {
        instruction_operands.emplace_back(create_operands(mnemonic, curr_operands, function_variables));
    }

    return instruction_operands; 
}


MNEMONIC get_mnemonic_from_gimple_assign(const std::string& gimple_assign)
{
    std::string gimple_assign_body = get_substring_between(gimple_assign, "<", ">");
    std::vector<std::string> gimple_expressions = split_gimple_instruction(gimple_assign_body);
    MNEMONIC mnemonic = get_mnemonic(gimple_expressions);
    return mnemonic;
}

MNEMONIC get_mnemonic_from_gimple_conditional(const std::string& gimple_assign)
{
    std::string gimple_assign_body = get_substring_between(gimple_assign, "<", ">");
    std::vector<std::string> gimple_expressions = split_gimple_instruction(gimple_assign_body);
    MNEMONIC mnemonic = get_mnemonic(gimple_expressions);
    return mnemonic;
}

MNEMONIC get_mnemonic_from_gimple_return(const std::string& gimple_return)
{
    MNEMONIC mnemonic = MNEMONIC::RET_NONE;
    std::string gimple_return_body = get_substring_between(gimple_return, "<", ">");
    std::vector<std::string> gimple_expressions = split_gimple_instruction(gimple_return_body);
    if(gimple_expressions.at(0) != "NULL")
    {
        mnemonic = MNEMONIC::RET;
    }
    return mnemonic;
}


MNEMONIC get_mnemonic_from_gimple(const std::string& gimple_instruction)
{
    MNEMONIC mnemonic = MNEMONIC::NIL;
    switch(decode_gimple_kind(gimple_instruction))
    {
        case GIMPLE_KIND::GIMPLE_ASSIGN: 
        {
            mnemonic = get_mnemonic_from_gimple_assign(gimple_instruction);
            break;
        }
        case GIMPLE_KIND::GIMPLE_BB:
        {
            mnemonic = MNEMONIC::BB;
            break;
        }
        case GIMPLE_KIND::GIMPLE_CALL:
        {
            mnemonic = MNEMONIC::CALL;
            break;
        }
        case GIMPLE_KIND::GIMPLE_CONDITIONAL_JUMP:
        {
            mnemonic = get_mnemonic_from_gimple_conditional(gimple_instruction);
            break;
        }
        case GIMPLE_KIND::GIMPLE_PHI:
        {
            break;
        }
        case GIMPLE_KIND::GIMPLE_UNCONDITIONAL_JUMP:
        {
            mnemonic = MNEMONIC::JUMP;
            break;
        }
        case GIMPLE_KIND::GIMPLE_RETURN:
        {
            mnemonic = get_mnemonic_from_gimple_return(gimple_instruction);
            break;
        }

    }

    return mnemonic;

}

std::vector<std::string> get_operands_from_gimple_assign(const std::string& gimple_instruction)
{
    std::string gimple_assign_body = get_longest_substring_between(gimple_instruction, "<", ">");
    std::vector<std::string> gimple_expressions = split_gimple_instruction(gimple_assign_body);

    gimple_expressions.erase(gimple_expressions.begin());
    auto NULL_expressions = std::remove_if(gimple_expressions.begin(), gimple_expressions.end(), [](const auto& t){return t == "NULL";});
    gimple_expressions.erase(NULL_expressions, gimple_expressions.end());

    return gimple_expressions;
}

std::vector<std::string> get_operands_from_gimple_bb(const std::string& gimple_instruction)
{
    std::string gimple_bb_number = get_substring_between(gimple_instruction, " ", ">");
    return std::vector<std::string>{gimple_bb_number};
}

std::vector<std::string> get_operands_from_gimple_call(const std::string& gimple_instruction)
{
    std::string gimple_call_body = get_substring_between(gimple_instruction, "<", ">");
    std::vector<std::string> gimple_expressions = split_gimple_instruction(gimple_call_body);

    return gimple_expressions;
}

std::vector<std::string> get_operands_from_gimple_jump(const std::string& gimple_instruction)
{
    std::string gimple_jump_body = get_substring_between(gimple_instruction, "<", ">");
    std::string gimple_bb_number = gimple_jump_body.substr(gimple_jump_body.find(" ") + 1);
    return std::vector<std::string>{gimple_bb_number};
}

std::vector<std::string> get_operands_from_gimple_return(const std::string& gimple_instruction)
{
    std::string gimple_return_body = get_substring_between(gimple_instruction, "<", ">");
    std::vector<std::string> gimple_expressions = split_gimple_instruction(gimple_return_body);
    return gimple_expressions;
}

std::vector<std::string> get_operands_from_gimple_conditional(const std::string& gimple_instruction)
{
    std::string gimple_cond_body = get_substring_between(gimple_instruction, "<", ">");
    std::vector<std::string> gimple_expressions = split_gimple_instruction(gimple_cond_body);
    
    gimple_expressions.erase(gimple_expressions.begin());

    auto NULL_expressions = std::remove_if(gimple_expressions.begin(), gimple_expressions.end(), [](const auto& t){return t == "NULL";});
    gimple_expressions.erase(NULL_expressions, gimple_expressions.end());

    std::string gimple_true_target = gimple_instruction.substr(gimple_instruction.find("goto"));
    gimple_true_target = get_substring_between(gimple_true_target, "<", ">");
    gimple_true_target = gimple_true_target.substr(gimple_true_target.find(" ") + 1);
    gimple_expressions.emplace_back(gimple_true_target);

    std::string gimple_false_target = gimple_instruction.substr(gimple_instruction.rfind("goto"));
    gimple_false_target = get_substring_between(gimple_false_target, "<", ">");
    gimple_false_target = gimple_false_target.substr(gimple_false_target.find(" ") + 1);
    gimple_expressions.emplace_back(gimple_false_target);

    return gimple_expressions;
}

std::vector<std::string> get_operands_from_gimple(const std::string& gimple_instruction)
{
    std::vector<std::string> operands;
    switch(decode_gimple_kind(gimple_instruction))
    {
        case GIMPLE_KIND::GIMPLE_ASSIGN: 
        {
            operands = get_operands_from_gimple_assign(gimple_instruction);
            break;
        }
        case GIMPLE_KIND::GIMPLE_BB:
        {
            operands = get_operands_from_gimple_bb(gimple_instruction);
            break;
        }
        case GIMPLE_KIND::GIMPLE_CALL:
        {
            operands = get_operands_from_gimple_call(gimple_instruction);
            break;
        }
        case GIMPLE_KIND::GIMPLE_CONDITIONAL_JUMP:
        {
            operands = get_operands_from_gimple_conditional(gimple_instruction);
            break;
        }
        case GIMPLE_KIND::GIMPLE_PHI:
        {
            break;
        }
        case GIMPLE_KIND::GIMPLE_UNCONDITIONAL_JUMP:
        {
            operands = get_operands_from_gimple_jump(gimple_instruction);
            break;
        }
        case GIMPLE_KIND::GIMPLE_RETURN:
        {
            operands = get_operands_from_gimple_return(gimple_instruction);
            break;
        }

    }   
    return operands;
}

std::string sanitize_array(const std::string& array, const std::vector<VariableMeta>& variable_metas)
{
        std::string sanitized_array = array.substr(0, array.find('['));

        //split all indices, sanitize them and finally recombine it
        boost::smatch match;
        boost::regex index_expression(R"(\[([^\]]*)\])");
        std::string::const_iterator gimple_expr_begin = array.cbegin();
        std::string::const_iterator gimple_expr_end = array.cend();
        while (boost::regex_search(gimple_expr_begin, gimple_expr_end, match, index_expression)) {
            std::string sanitized_index = sanitize_operand(match[1], variable_metas);
            sanitized_array += "[" + sanitized_index + "]";
            gimple_expr_begin = match[0].second;
        }
        return sanitized_array;
}

std::string sanitize_real_variable(const std::string& real_variable, const std::vector<VariableMeta>& variable_metas)
{
    size_t pos = real_variable.find_first_of('.');

    std::string sanitized_variable;
    if(pos == std::string::npos)
    {
        sanitized_variable = real_variable;
    }
    else
    {
        sanitized_variable = real_variable.substr(0, pos + 1);
    }

    std::string amphersand = "";
    if(sanitized_variable.at(0) == '&')
    {
        sanitized_variable = sanitized_variable.substr(1);
        amphersand = "&";
    }

    std::string shortened_expr = sanitized_variable;
    while(std::find_if(variable_metas.cbegin(), variable_metas.cend(), [shortened_expr](const auto& t){return t.name == shortened_expr;}) == variable_metas.end())
    {
        if(shortened_expr.find('.') != std::string::npos)
        {
            shortened_expr.clear();
            break;
        }

        if(shortened_expr.find('_') == std::string::npos)
        {
            shortened_expr.clear();
            break;
        }
        shortened_expr = shortened_expr.substr(0, shortened_expr.find_last_of('_'));
    }

    if(!shortened_expr.empty())
    {
        sanitized_variable = shortened_expr;
    }
    
    return amphersand + sanitized_variable;
}

std::string sanitize_operand(const std::string& operand, const std::vector<VariableMeta>& variable_metas)
{
    std::string sanitized_operand = operand;

    if(sanitized_operand == "NULL")
    {
        return sanitized_operand;
    }

    if(gimple_variable_is_pointer(sanitized_operand))
    {
        sanitized_operand = sanitized_operand.substr(sanitized_operand.find_last_of("*") + 1);
    }

    if(gimple_variable_is_array(sanitized_operand))
    {
        sanitized_operand = sanitize_array(sanitized_operand, variable_metas);
    }

    if(gimple_variable_is_real(sanitized_operand))
    {
        sanitized_operand = sanitize_real_variable(sanitized_operand, variable_metas);
    }

    return sanitized_operand;

}

std::vector<std::string> demangle_operand(const std::string& operand)
{
    //this is currently the only mangled operand, if new mangled versions appear: outsource the code to its own function and make a case decision
    if(!operand.starts_with("MEM["))
    {
        return std::vector<std::string>{operand};
    }

    std::vector<std::string> sanitized_operand;

    //discard "MEM[" "]"
    std::string shortened_operand_mem = operand.substr(4, operand.size() - 5);

    //remove potential cast
    size_t cast_start = shortened_operand_mem.find('(');
    size_t cast_end = shortened_operand_mem.find(')', cast_start);

    if ((cast_start != std::string::npos) && (cast_end != std::string::npos) && (cast_end > cast_start)) 
    {
        shortened_operand_mem.erase(cast_start, cast_end - cast_start + 1);
    }

    //split at " + "
    size_t pos = shortened_operand_mem.find(" + ");
    std::string first_gimple_expr = shortened_operand_mem.substr(0, pos);
    std::string second_gimple_expr = shortened_operand_mem.substr(pos + 3);
    second_gimple_expr = second_gimple_expr.substr(0, second_gimple_expr.size() - 1);

    sanitized_operand.emplace_back(first_gimple_expr);
    sanitized_operand.emplace_back(second_gimple_expr);

    return sanitized_operand;

}

std::vector<std::string> sanitize_operands(const MNEMONIC mnemonic, const std::vector<std::string>& operands, const std::vector<VariableMeta>& variable_metas)
{
    std::vector<std::string> sanitized_operands;
    switch(mnemonic)
    {
        case MNEMONIC::DATA:
        case MNEMONIC::CONSTRUCTOR:
        case MNEMONIC::NIL:
        {
            sanitized_operands = operands;
            break;
        }
        case MNEMONIC::CALL:
        {
            std::transform(operands.cbegin()+1, operands.cend(), std::back_inserter(sanitized_operands), [variable_metas](const auto& t){return sanitize_operand(t, variable_metas);});
            sanitized_operands.insert(sanitized_operands.cbegin(), operands.at(0));
            break;
        }
        case MNEMONIC::ADD:
        case MNEMONIC::AND:
        case MNEMONIC::BB:
        case MNEMONIC::FUNC_MOV:
        case MNEMONIC::LOAD:
        case MNEMONIC::LOAD_DATA:
        case MNEMONIC::NEG:
        case MNEMONIC::NOT:
        case MNEMONIC::MOV:
        case MNEMONIC::MUL:
        case MNEMONIC::JUMP:
        case MNEMONIC::JUMP_EQ:
        case MNEMONIC::JUMP_GE:
        case MNEMONIC::JUMP_GT:
        case MNEMONIC::JUMP_LE:
        case MNEMONIC::JUMP_LT:
        case MNEMONIC::JUMP_NE:
        case MNEMONIC::RET:
        case MNEMONIC::RET_NONE:
        case MNEMONIC::SHIFT_LEFT:
        case MNEMONIC::SHIFT_RIGHT:
        case MNEMONIC::STORE:
        case MNEMONIC::SUB:
        case MNEMONIC::SXT:
        case MNEMONIC::UXT:
        case MNEMONIC::XOR:
        {
            std::transform(operands.cbegin(), operands.cend(), std::back_inserter(sanitized_operands), [variable_metas](const auto& t){return sanitize_operand(t, variable_metas);});
            break;
        }
        case MNEMONIC::POP:
        case MNEMONIC::PUSH:
        {
            break;
        }
        case MNEMONIC::VCALLANNOTATION:
        case MNEMONIC::VINPUTANNOTATION:
        case MNEMONIC::VANNOTATION:
        case MNEMONIC::BX:
        {
            break;
        }
    }

    return sanitized_operands;
}


std::vector<MNEMONIC> get_mnemonics(const std::vector<std::string>& body)
{
    std::vector<MNEMONIC> mnemonics_per_instruction;
    std::transform(body.cbegin(), body.cend(), std::back_inserter(mnemonics_per_instruction), [](const auto& t){return get_mnemonic_from_gimple(t);});

    return mnemonics_per_instruction;
}

std::vector<variant_instruction> create_instructions(const std::vector<MNEMONIC>& mnemonics, const std::vector<std::vector<variant_operand>>& operands)
{
    std::vector<variant_instruction> instructions;
    InstructionFactory instruction_factory;
    for (const auto& [mnemonic, curr_operands] : std::views::zip(mnemonics, operands)) 
    {
        instructions.emplace_back(instruction_factory.create(mnemonic, curr_operands));
    }

    return instructions;
}

FunctionData create_function_data(const std::vector<MNEMONIC>& mnemonics, const std::vector<std::vector<std::string>>& operands)
{
    FunctionData function_data;

    for (const auto& [mnemonic, curr_operands] : std::views::zip(mnemonics, operands)) 
    {
        if(mnemonic != MNEMONIC::DATA)
        {
            continue;
        }

        //all we do here is to bring the string which represents the data for the data section into the correct format

        auto decimal_to_octal = [](uint8_t n)
                                            {
                                                    int remainder; 
                                                    uint32_t octal = 0, i = 1;
                                                
                                                    while(n != 0) {
                                                        remainder = n%8;
                                                        n = n/8;
                                                        octal = octal + (remainder*i);
                                                        i = i*10;
                                                    }
                                                    return octal;
                                            };

        std::string name = curr_operands.at(0);
        std::string data = curr_operands.at(1);

        std::string tmp_data = data.substr(1, data.rfind("\"") - 1);
        //transform into correct format (hex numbers need to be converted into octal representatio)
        std::string sanitized_data = "";
        boost::regex expression("\\\\x[0-9A-Fa-f]{2}"); //detect string of form \x?? where ? is any hex value
        boost::regex newline_expression("\\\\n");
        for(uint32_t i = 0; i < tmp_data.size(); ++i){
            std::string tmp = tmp_data.substr(i, 4);
            
            if(boost::regex_match(tmp, expression)){
                uint32_t hex_string_to_int;   
                tmp = tmp.substr(2, std::string::npos);
                std::istringstream iss(tmp);
                iss >> std::hex >> hex_string_to_int;
                uint32_t octal_number = decimal_to_octal(hex_string_to_int);

                std::string str = std::to_string(octal_number);
                std::ostringstream os;
                os << std::setw(3) << std::setfill('0') << str;
                str = os.str();
                sanitized_data += "\\" + str;
                i+=3;
            }
            else if(tmp.at(0) == '\\'){
                if(tmp.at(1) == '\\'){
                    sanitized_data += "\\\\";
                }
                else if(tmp.at(1) == 'n'){
                    sanitized_data += "\\012";
                }
                else if(tmp.at(1) == 'v'){
                    sanitized_data += "\\013";
                }
                else if(tmp.at(1) == 'r'){
                    sanitized_data += "\\015";
                }
                else if(tmp.at(1) == 't'){
                    sanitized_data += "\\011";
                }
                else if(tmp.at(1) == '\''){
                    sanitized_data += "\\\'";
                }
                else if(tmp.at(1) == '"'){
                    sanitized_data += "\\\"";
                }
                else if(tmp.at(1) == 'f'){
                    sanitized_data += "\\014";
                }
                else if(tmp.at(1) == 'b'){
                    sanitized_data += "\\010";
                }
                else{
                    throw std::runtime_error("parsing string array: can not identify byte value");
                }
                i+=1;
            }
            else{
                tmp = tmp.substr(0, 1);
                sanitized_data += tmp;
            }
        }

        function_data.add_data(name, sanitized_data);

    }

    return function_data;
}


std::pair<std::vector<MNEMONIC>, std::vector<std::vector<std::string>>> remove_function_data_from_instructions(std::vector<MNEMONIC> mnemonics, std::vector<std::vector<std::string>> operands)
{
    auto indices_view = std::views::iota(size_t{0}, mnemonics.size())
                        | std::views::filter([mnemonics](const auto& t){return mnemonics.at(t) == MNEMONIC::DATA;});

    std::vector<uint32_t> data_indices;
    std::ranges::copy(indices_view, std::back_inserter(data_indices));

    std::reverse(data_indices.begin(), data_indices.end());
    for(const auto& index: data_indices)
    {
        mnemonics.erase(mnemonics.begin() + index);
        operands.erase(operands.begin() + index);
    }
    return std::make_pair(mnemonics, operands);
}


std::vector<std::string> remove_function_data_from_variables(std::vector<std::string> variables, const FunctionData& function_data)
{
    for(const auto& data: function_data.m_data_section)
    {
        variables.erase(std::remove_if(variables.begin(), variables.end(), [data_name = data.first](const auto& t){return gimple_variable_is_array(t) && (t.substr(t.find_last_of(" ") + 1).starts_with(data_name));}), variables.end());
    }
    return variables;
}

std::vector<std::vector<std::string>> get_operands(const std::vector<MNEMONIC>& mnemonics, const std::vector<std::string>& body, const std::vector<VariableMeta>& variable_metas)
{

    std::vector<std::vector<std::string>> operands_per_instruction;
    std::transform(body.cbegin(), body.cend(), std::back_inserter(operands_per_instruction), [](const auto& t){return get_operands_from_gimple(t);});

    std::vector<std::vector<std::string>> demangled_operands_per_instruction;
    for(const auto& operands: operands_per_instruction)
    {

        std::vector<std::string> demangled_operands;
        for(const auto& operand: operands)
        {
            std::vector<std::string> demangled_operand = demangle_operand(operand);
            demangled_operands.insert(demangled_operands.end(), demangled_operand.begin(), demangled_operand.end());
        }

        demangled_operands_per_instruction.emplace_back(demangled_operands);
    }

    std::vector<std::vector<std::string>> sanitized_operands_per_instruction;

    for (const auto& [mnemonic, operands] : std::views::zip(mnemonics, demangled_operands_per_instruction)) {
        std::vector<std::string> sanitized_operands = sanitize_operands(mnemonic, operands, variable_metas);
        sanitized_operands_per_instruction.emplace_back(sanitized_operands);
    }

    return sanitized_operands_per_instruction;
}

/**
 * @brief The stack is created by giving all local arrays in the initial variables list their respective stack space. Additionally every address variable (not array!) operand needs a stack position as well
 * 
 * @param variables 
 * @param operands 
 * @return Stack 
 */
Stack parse_function_stack(const std::vector<std::string>& local_array_variables, const std::vector<std::vector<std::string>>& operands)
{
    uint32_t initial_stack_offset = 0;
    Stack initial_stack(initial_stack_offset);

    std::set<std::string> local_address_variables;
    for(const std::vector<std::string>& current_operands: operands)
    {
        for (std::string local_address_variable : current_operands | std::views::filter([local_array_variables](const auto& current_operand)
                                                                                                                        {return (!gimple_variable_is_virtual(current_operand)) && 
                                                                                                                                (gimple_variable_is_address(current_operand) && 
                                                                                                                                (!gimple_variable_is_array(current_operand))) &&
                                                                                                                                (std::find_if(local_array_variables.cbegin(), local_array_variables.cend(), [current_operand](const auto& t){
                                                                                                                                    return t.starts_with(current_operand.substr(1));
                                                                                                                                }) == local_array_variables.cend());})) 
        {
            initial_stack.update_stack(local_address_variable);
        }
    }

    for(const auto& local_array_variable: local_array_variables)
    {
        std::string array_name = local_array_variable.substr(0, local_array_variable.find("["));
        std::string string_dimensions = get_string_dimensions(local_array_variable);
        std::vector<uint32_t> dimensions = get_multiple_array_dimensions(string_dimensions);
        initial_stack.update_stack(array_name, dimensions);
    }

    return initial_stack;
}


std::vector<std::string> get_gimple_body(const std::vector<std::string>& vectorized_gimple)
{
    auto first_bb = std::find_if(vectorized_gimple.cbegin(), vectorized_gimple.cend(), [](const auto& t){return t.contains("<bb");});
    auto closing_body = std::find_if(vectorized_gimple.cbegin(), vectorized_gimple.cend(), [](const auto& t){return t == "}";});
    return std::vector<std::string>(first_bb, closing_body);
}

std::vector<std::string> get_gimple_variables(const std::vector<std::string>& gimple_body)
{
    auto first_bb = std::find_if(gimple_body.cbegin(), gimple_body.cend(), [](const auto& t){return t.contains("<bb");});
    return std::vector<std::string>(gimple_body.begin(), first_bb);
}

/**
 * @brief gimple_cond is divided into four lines, to efficiently decode it we merge it as one line
 * 
 * @param lines 
 * @return auto 
 */
auto merge_gimple_cond(std::vector<std::string> lines) {
    std::vector<uint32_t> gimple_cond_indices;

    for (auto [idx, line] : lines | std::views::enumerate) {
        if (line.find("gimple_cond") != std::string::npos) gimple_cond_indices.emplace_back(idx);
    }

    for(const auto& cond_index : gimple_cond_indices)
    {
        lines.at(cond_index) = std::accumulate(lines.begin() + cond_index, lines.begin() + cond_index + 4, std::string{}, [](std::string accu, const std::string& elem){if (accu.empty()){ accu = elem;} else{ accu += " " + elem;} return accu;});
    }

    for(auto rit_indices = gimple_cond_indices.rbegin(); rit_indices != gimple_cond_indices.rend(); ++rit_indices)
    {
        lines.erase(lines.begin() + (*rit_indices) + 1, lines.begin() + (*rit_indices) + 4);
    }

    return lines;
}

std::vector<std::string> represent_gimple_file_as_string_vector(std::ifstream& gimple_file)
{
    auto read_lines = [](std::ifstream& file) {
        std::vector<std::string> lines;
        std::string line;
        while (std::getline(file, line)) {
            lines.push_back(line);
        }
        return lines;
    };

    std::vector<std::string> vectorized_gimple = read_lines(gimple_file);

    auto remove_leading_whitespaces = [](std::string& s) {
        s.erase(s.begin(),
                std::find_if(s.begin(), s.end(),
                             [](unsigned char ch) { return !std::isspace(ch); }));
    };

    auto remove_trailing_semicolon = [](std::string& s) {
        if (!s.empty() && s.back() == ';') s.pop_back();
    };


    std::ranges::for_each(vectorized_gimple, [&](std::string& s){
        remove_leading_whitespaces(s);
        remove_trailing_semicolon(s);
    });

    std::erase_if(vectorized_gimple, [](const std::string& s){ return s.empty(); });

    vectorized_gimple = merge_gimple_cond(vectorized_gimple);
    
    return vectorized_gimple;
}

std::vector<std::vector<std::string>> align_gimple_call_input_operands(std::vector<std::vector<std::string>> gimple_operands, const std::vector<MNEMONIC>& mnemonics, const FunctionInputs& function_inputs, [[maybe_unused]] const FunctionInternalCalls function_calls)
{
    for(auto&& [operands, mnemonic]: std::views::zip(gimple_operands, mnemonics))
    {
        if(mnemonic != MNEMONIC::CALL)
        {
            continue;
        }

        if(!std::ranges::any_of(function_inputs.m_names, [operands](const auto& t){return std::ranges::find(operands, t) != operands.end();}))
        {
            continue;
        }

        //at this point we have all call operands that use input variables

        std::string call_name = operands.at(0);
        auto [call_arguments, call_return] = function_calls.m_internal_calls.at(call_name);

        //here we check if all input operands match in the operands size between what was declared in the annotation.json files between the inputs and call arguments
        for(uint32_t argument_idx = 0; argument_idx < call_arguments.size(); ++argument_idx)
        {
            uint32_t operand_idx = argument_idx + 2;

            auto it_function_input_name = std::find(function_inputs.m_names.cbegin(), function_inputs.m_names.cend(), operands.at(operand_idx));
            if(it_function_input_name == function_inputs.m_names.cend())
            {
                continue;
            }

            uint32_t function_input_idx = std::distance(function_inputs.m_names.begin(), it_function_input_name);
            if(call_arguments.at(argument_idx).m_amount_elts == function_inputs.m_amount_elts.at(function_input_idx))
            {
                continue;
            }

            //argument sizes do not match
            operands.at(operand_idx) = "&" + operands.at(operand_idx) + "[0]";
            
        }
        
    }

    return gimple_operands;
}

std::vector<MNEMONIC> refine_mnemonics_based_on_signedness(std::vector<MNEMONIC>&& mnemonics, const std::vector<std::vector<std::string>>& gimple_operands, const std::vector<VariableMeta>& variable_metas)
{
    for(auto&& [operands, mnemonic]: std::views::zip(gimple_operands, mnemonics))
    {
        if(mnemonic != MNEMONIC::MOV)
        {
            continue;
        }

        std::string dest_gimple_operand = operands.at(0);
        std::string src_gimple_operand = operands.at(1);

        auto it_dest_meta = std::find_if(variable_metas.cbegin(), variable_metas.cend(), [dest_gimple_operand](const auto& t){
            if(gimple_variable_is_real(dest_gimple_operand) && (dest_gimple_operand.ends_with('.')))
            {
                return t.name.starts_with(dest_gimple_operand);
            }
            else
            {
                return t.name == dest_gimple_operand;
            }
        });

        auto it_src_meta = std::find_if(variable_metas.cbegin(), variable_metas.cend(), [src_gimple_operand](const auto& t){
            if(gimple_variable_is_real(src_gimple_operand) && (src_gimple_operand.ends_with('.')))
            {
                return t.name.starts_with(src_gimple_operand);
            }
            else
            {
                return t.name == src_gimple_operand;
            }
        });

        if((it_dest_meta->signedness == SIGNEDNESS::SIGNED) && (it_src_meta->signedness == SIGNEDNESS::UNSIGNED))
        {
            mnemonic = MNEMONIC::SXT;
        }
        else if((it_dest_meta->signedness == SIGNEDNESS::UNSIGNED) && (it_src_meta->signedness == SIGNEDNESS::SIGNED))
        {
            mnemonic = MNEMONIC::UXT;
        }

    }
    return std::move(mnemonics);
}


/**
 * @brief parse the gimple file, parse the text and transform it into internal data structure
 * 
 * @param function
 */
GimpleData parse_gimple(const ParserConfig config, const FunctionInputs function_inputs, const FunctionInternalCalls function_calls)
{



    create_gimple_file(config);
    auto gimple_file = get_file(config.m_source_file_path + config.m_source_file_name + ".019t.ssa");
    move_gimple_file_to_function_body(gimple_file);
    std::vector<std::string> vectorized_gimple = represent_gimple_file_as_string_vector(gimple_file);

    std::vector<std::string> variables = get_gimple_variables(vectorized_gimple);
    std::vector<std::string> body = get_gimple_body(vectorized_gimple);

    std::vector<VariableMeta> variable_metas;
    std::transform(variables.begin(), variables.end(), std::back_inserter(variable_metas), [](const auto& variable){
        std::string name = variable.substr(variable.find_last_of(" ") + 1);
        name = name.substr(0, name.find("["));
        std::string data_type_and_signedness = variable.substr(0,variable.find_last_of(" "));
        data_type_and_signedness = data_type_and_signedness.substr(0, data_type_and_signedness.find(" *"));
        data_type_and_signedness = data_type_and_signedness.substr(0, data_type_and_signedness.find_first_of("["));
        auto [data_type, signedness] = get_data_size_and_signedness(data_type_and_signedness);
        return VariableMeta(name, data_type, signedness);
    });

    std::transform(function_inputs.m_names.begin(), function_inputs.m_names.end(), std::back_inserter(variable_metas), [](const auto& input){
        return VariableMeta(input, DATA_SIZE::WORD, SIGNEDNESS::UNSIGNED); //TODO: make more generic
    });


    std::vector<MNEMONIC> instruction_mnemonics = get_mnemonics(body);
    std::vector<std::vector<std::string>> gimple_operands = get_operands(instruction_mnemonics, body, variable_metas); //get operands reuqires function_variables for sanitization
    instruction_mnemonics = refine_mnemonics_based_on_signedness(std::move(instruction_mnemonics), gimple_operands, variable_metas);

    gimple_operands = align_gimple_call_input_operands(gimple_operands, instruction_mnemonics, function_inputs, function_calls);


    FunctionData function_data = create_function_data(instruction_mnemonics, gimple_operands);
    FunctionVariables function_variables = FunctionVariables(variable_metas, gimple_operands, function_inputs);

    const std::vector<std::vector<variant_operand>> instruction_operands = create_instruction_operands(instruction_mnemonics, gimple_operands, function_variables);

    std::vector<std::string> local_array_names;
    auto local_array_names_view = variables | std::views::filter([function_data](const auto& gimple_variable){       std::string variable_name = gimple_variable.substr(gimple_variable.find_last_of(" ") + 1);
                                                                                                                        return (!gimple_variable_is_virtual(variable_name)) && 
                                                                                                                        gimple_variable_is_array(variable_name) && 
                                                                                                                        (!function_data.contains(variable_name.substr(0, variable_name.find("[")))) ;})
                                            | std::views::transform([](const auto& gimple_variable){return gimple_variable.substr(gimple_variable.find_last_of(" ") + 1);});

    std::ranges::copy(local_array_names_view, std::back_inserter(local_array_names));
    return GimpleData{create_instructions(instruction_mnemonics, instruction_operands), std::move(function_variables), parse_function_stack(local_array_names, gimple_operands), function_data};
}

#include "../../inc/symbolic/symbolic_step.hpp"
#include "../../inc/function/utils.hpp"
#include <cassert>
#include "../../inc/parser/utils.hpp"
#include <cmath>
#include <ranges>
#include <numeric>
#include <regex>

variant_annotation get_operand_annotation(const variant_operand& operand, const AnnotationTracker& annotation_tracker)
{
    variant_annotation annotation;
    std::visit([&annotation, annotation_tracker](auto&& arg) 
    {
        using T = std::decay_t<decltype(arg)>;
        
        if constexpr (std::is_same_v<T, RegisterOperand> || std::is_same_v<T, ConstOperand>) 
        {
            annotation = annotation_tracker.get_annotation(arg.get_data());
        }
        else if constexpr(std::is_same_v<T, AnnotationOperand>)
        {
            annotation = arg.get_data();
        }
    }, operand);

    return annotation;
}

// Collect all distinct GiNaC::symbol objects in an expression
std::set<GiNaC::ex, GiNaC::ex_is_less> collect_symbols(const GiNaC::ex &expr) {
    std::set<GiNaC::ex, GiNaC::ex_is_less> result;

    std::function<void(const GiNaC::ex &)> recurse = [&](const GiNaC::ex &e) {
        if (GiNaC::is_a<GiNaC::symbol>(e)) 
        {
            const GiNaC::symbol s = GiNaC::ex_to<GiNaC::symbol>(e);
            result.insert(s);
            return;
        } 

        for (uint32_t i = 0; i < e.nops(); ++i)
        {
            recurse(e.op(i));
        }
        
    };

    recurse(expr);
    return result;
}

std::set<GiNaC::ex, GiNaC::ex_is_less> collect_symbols_wo_randomness(const GiNaC::ex &expr) {
    std::set<GiNaC::ex, GiNaC::ex_is_less> result;

    std::function<void(const GiNaC::ex &)> recurse = [&](const GiNaC::ex &e) {
        if (GiNaC::is_a<GiNaC::symbol>(e)) 
        {
            const GiNaC::symbol s = GiNaC::ex_to<GiNaC::symbol>(e);
            if(!s.get_name().starts_with("comems_randomness"))
            {
                result.insert(s);
            }
            return;
        } 

        for (uint32_t i = 0; i < e.nops(); ++i)
        {
            recurse(e.op(i));
        }
        
    };

    recurse(expr);
    return result;
}

bool expr_contains_symbol(GiNaC::ex expr, GiNaC::symbol symbol)
{
    auto symbols = collect_symbols(expr);
    return symbols.find(symbol) != symbols.end();
}

GiNaC::ex remap_symbols(const GiNaC::ex& expr, const std::vector<std::pair<GiNaC::ex, GiNaC::ex>>& remap) {

    GiNaC::exmap m;
    for (auto &[from, to] : remap)
    {
        m[from] = to;
    }

    return expr.subs(m);
}

int32_t get_current_expr_numeric(const variant_annotation& annotation)
{
    int32_t numeric = std::visit([](auto&& arg) -> int32_t {
        using T = std::decay_t<decltype(arg)>;
        
        if constexpr (std::is_same_v<T, NilAnnotation>) 
        {
            return 0;
        }
        else if constexpr (std::is_same_v<T, VariableAnnotation> || std::is_same_v<T, ConstAnnotation> || std::is_same_v<T, MemoryAnnotation>)
        {
            if(is_current_expr_numeric(arg))
            {
                return GiNaC::ex_to<GiNaC::numeric>(get_current_expr(arg)).to_int();

            }
            else
            {
                throw std::runtime_error("can not get address offset from any other than NilAnnotation or ConstAnnotation");
            }
        }
        else
        {
            throw std::runtime_error("can not get address offset from any other than NilAnnotation or ConstAnnotation");
        }
    }, annotation);
    return numeric;
}

std::vector<SymbolicStepAnnotation> symbolic_step([[maybe_unused]]const NilInstruction& instruction, [[maybe_unused]]const AnnotationTracker& annotation_tracker)
{
    return std::vector<SymbolicStepAnnotation>{};
}

std::vector<SymbolicStepAnnotation> symbolic_step([[maybe_unused]]const ALUOneSrcInstruction& instruction, [[maybe_unused]]const AnnotationTracker& annotation_tracker)
{
    std::vector<variant_operand> operands = instruction.get_operands();

    variant_annotation annotation_dest = get_operand_annotation(operands.at(0), annotation_tracker);   
    variant_annotation annotation_src1 = get_operand_annotation(operands.at(1), annotation_tracker);

    switch(instruction.get_mnemonic())
    {
        case MNEMONIC::MOV:
        {

            if(annotation_is_constant(annotation_src1))
            {
                annotation_dest = create_variable_annotation(annotation_dest, get_current_expr(annotation_src1));
            }
            else
            {
                annotation_dest = annotation_src1;
            }
            break;
        }
        case MNEMONIC::NEG:
        {
            GiNaC::ex new_expression = -get_current_expr(annotation_src1);
            annotation_dest = create_variable_annotation(annotation_dest, new_expression);
            break;
        }
        case MNEMONIC::NOT:
        {
            GiNaC::ex new_expression = get_current_expr(annotation_src1) + 1;
            annotation_dest = create_variable_annotation(annotation_dest, new_expression);
            break;
        }
        case MNEMONIC::FUNC_MOV:
        {
            annotation_dest = annotation_src1;
            break;
        }
        case MNEMONIC::SXT:
        case MNEMONIC::UXT:
        {
            GiNaC::ex new_expression = get_current_expr(annotation_src1);
            annotation_dest = create_variable_annotation(annotation_dest, new_expression);
            break;
        }
        default: throw std::runtime_error("unkown ALUOneSrcInstruction mnemonic");
    }

    std::vector<SymbolicStepAnnotation> collected_annotations;

    if(operand_is_register(operands.at(1)))
    {
        collected_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, get_register_operand(operands.at(1)).get_data(), annotation_src1, OpType::SRC));
    }

    collected_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, get_register_operand(operands.at(0)).get_data(), annotation_dest, OpType::DEST));
    
    return collected_annotations; 
}

template<typename T>
requires std::same_as<T, ConstAnnotation> || std::same_as<T, VariableAnnotation>
variant_annotation add(const variant_annotation& annotation_dest, const PointerAnnotation& annotation_src1, const T& annotation_src2) {
    assert(is_current_expr_numeric(annotation_src2));
    int32_t ptr_offset = get_current_expr_numeric(annotation_src2);
    ptr_offset = normalize_offset_by_data_width(ptr_offset);
    GiNaC::ex new_expression = get_pointer_annotation(annotation_src1).get_sexpr_at_offset(ptr_offset).get_current_expression();

    return create_pointer_annotation(annotation_dest, std::vector<GiNaC::ex>{new_expression});
}

template<typename T>
requires std::same_as<T, ConstAnnotation> || std::same_as<T, VariableAnnotation>
variant_annotation add(const variant_annotation& annotation_dest, [[maybe_unused]]const DataSectAnnotation& annotation_src1, const T& annotation_src2) {

    GiNaC::ex expr = get_current_expr(annotation_src2);
    std::set<GiNaC::ex, GiNaC::ex_is_less> symbols = collect_symbols(expr);
    assert(symbols.size() <= 1);
    return create_datasect_annotation(annotation_dest, *symbols.begin());
}

template<typename B>
requires std::same_as<B, ConstAnnotation> || std::same_as<B, VariableAnnotation>
variant_annotation add([[maybe_unused]]const variant_annotation& annotation_dest, [[maybe_unused]] const MemoryAnnotation& annotation_src1, [[maybe_unused]] const B& annotation_src2) {
    GiNaC::ex new_expression = get_current_expr(annotation_src1) + get_current_expr(annotation_src2);
    return create_memory_annotation(annotation_dest, new_expression);
}

template<typename B>
requires std::same_as<B, ConstAnnotation> || std::same_as<B, VariableAnnotation>
variant_annotation add([[maybe_unused]]const variant_annotation& annotation_dest, [[maybe_unused]] const ArrayAnnotation& annotation_src1, [[maybe_unused]] const B& annotation_src2) {
    assert(is_current_expr_numeric(annotation_src2));

    int32_t arr_offset = get_current_expr_numeric(annotation_src2);
    arr_offset = normalize_offset_by_data_width(arr_offset);

    std::vector<Sexpr> sexprs = get_array_annotation(annotation_src1).get_sexprs_at_offset(arr_offset);
    std::vector<GiNaC::ex> new_expressions;
    std::transform(sexprs.cbegin(), sexprs.cend(), std::back_inserter(new_expressions), [](const auto& t){return get_current_expr(t);});
    std::vector<uint32_t> new_shape = annotation_src1.get_shape();
    new_shape.erase(new_shape.begin());
    if(new_shape.empty())
    {
        return create_pointer_annotation(annotation_dest, new_expressions);
    }
    else
    {
        return create_array_annotation(annotation_dest, new_expressions, new_shape);
    }
}

template<typename T1, typename T2>
requires (std::same_as<T1, ConstAnnotation> || std::same_as<T1, VariableAnnotation>) && (std::same_as<T2, ConstAnnotation> || std::same_as<T2, VariableAnnotation>)
variant_annotation add(const variant_annotation& annotation_dest, const T1& annotation_src1, const T2& annotation_src2) {
    GiNaC::ex new_expression = get_current_expr(annotation_src1) + get_current_expr(annotation_src2);
    return create_variable_annotation(annotation_dest, new_expression);
}

/**
 * @brief This function will be quite large however the logic is separated per mnemonic, therefore only each individual mnemonic case must be considered at a time
 * 
 * @param instruction 
 * @param annotation_tracker 
 */
std::vector<SymbolicStepAnnotation> symbolic_step(const ALUTwoSrcInstruction& instruction, const AnnotationTracker& annotation_tracker)
{
    std::vector<variant_operand> operands = instruction.get_operands();

    variant_annotation annotation_dest = get_operand_annotation(operands.at(0), annotation_tracker);   
    variant_annotation annotation_src1 = get_operand_annotation(operands.at(1), annotation_tracker);
    variant_annotation annotation_src2 = get_operand_annotation(operands.at(2), annotation_tracker);
    switch(instruction.get_mnemonic())
    {
        case MNEMONIC::ADD:
        {
            annotation_dest = std::visit([](const auto& d, auto const& a, auto const& b) -> variant_annotation 
                {
                    using A = std::decay_t<decltype(a)>;
                    using B = std::decay_t<decltype(b)>;

                    if constexpr ((std::is_same_v<A, PointerAnnotation> && (std::is_same_v<B, ConstAnnotation> || std::is_same_v<B, VariableAnnotation>)) ||
                                (std::is_same_v<A, MemoryAnnotation> && (std::is_same_v<B, ConstAnnotation> || std::is_same_v<B, VariableAnnotation>)) ||
                                (std::is_same_v<A, ArrayAnnotation> && (std::is_same_v<B, ConstAnnotation> || std::is_same_v<B, VariableAnnotation>)) ||
                                (std::is_same_v<A, DataSectAnnotation> && (std::is_same_v<B, ConstAnnotation> || std::is_same_v<B, VariableAnnotation>)) ||
                                ((std::is_same_v<A, ConstAnnotation> || std::is_same_v<A, VariableAnnotation>) && (std::is_same_v<B, ConstAnnotation> || std::is_same_v<B, VariableAnnotation>)))
                    {
                        return add(d, a, b);
                    }
                    else 
                    {
                        throw std::logic_error("Invalid variant combination");
                    }
                }, annotation_dest, annotation_src1, annotation_src2);

            break;
        }
        case MNEMONIC::AND:
        {
            GiNaC::ex new_expression = get_current_expr(annotation_src1) * get_current_expr(annotation_src2);
            annotation_dest = create_variable_annotation(annotation_dest, new_expression);
            break;
        }
        case MNEMONIC::MUL:
        {
            GiNaC::ex new_expression = get_current_expr(annotation_src1) * get_current_expr(annotation_src2);
            annotation_dest = create_variable_annotation(annotation_dest, new_expression);
            break;
        }
        case MNEMONIC::SHIFT_LEFT:
        {      
            GiNaC::ex new_expression;
            if(is_current_expr_numeric(annotation_src1) && is_current_expr_numeric(annotation_src2))
            {
                new_expression = get_current_expr(annotation_src1) * GiNaC::pow(2, get_current_expr(annotation_src2));
                new_expression = new_expression.expand();
            }    
            else if((!annotation_is_constant(annotation_src1)) && annotation_is_constant(annotation_src2))
            {
                new_expression = get_current_expr(annotation_src1);
            }
            else
            {
                assert(false);
            }
            annotation_dest = create_variable_annotation(annotation_dest, new_expression);
            break;
        }
        case MNEMONIC::SHIFT_RIGHT:
        {
            GiNaC::ex new_expression;
            if(is_current_expr_numeric(annotation_src1) && is_current_expr_numeric(annotation_src2))
            {
                new_expression = get_current_expr(annotation_src1) / GiNaC::pow(2, get_current_expr(annotation_src2));
                new_expression = new_expression.expand();
            }    
            else if((!annotation_is_constant(annotation_src1)) && annotation_is_constant(annotation_src2))
            {
                new_expression = get_current_expr(annotation_src1);
            }
            else
            {
                assert(false);
            }
            annotation_dest = create_variable_annotation(annotation_dest, new_expression);
            break;
        }
        case MNEMONIC::SUB:
        {
            GiNaC::ex new_expression = get_current_expr(annotation_src1) - get_current_expr(annotation_src2);
            annotation_dest = create_variable_annotation(annotation_dest, new_expression);
            break;
        }
        case MNEMONIC::XOR:
        {
            GiNaC::ex new_expression = get_current_expr(annotation_src1) + get_current_expr(annotation_src2);
            annotation_dest = create_variable_annotation(annotation_dest, new_expression);
            break;
        }
        default: throw std::runtime_error("unkown ALUTwoSrcInstruction mnemonic");
    }

    std::vector<SymbolicStepAnnotation> collected_annotations;

    if(operand_is_register(operands.at(1)))
    {
        collected_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, get_register_operand(operands.at(1)).get_data(), annotation_src1, OpType::SRC));
    }

    if(operand_is_register(operands.at(2)))
    {
        collected_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, get_register_operand(operands.at(2)).get_data(), annotation_src2, OpType::SRC));
    }

    collected_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, get_register_operand(operands.at(0)).get_data(), annotation_dest, OpType::DEST));
    
    return collected_annotations; 
}

std::vector<SymbolicStepAnnotation> symbolic_step([[maybe_unused]]const BasicBlockHeaderInstruction& instruction, [[maybe_unused]]const AnnotationTracker& annotation_tracker)
{
    return std::vector<SymbolicStepAnnotation>{};
}

std::vector<SymbolicStepAnnotation> symbolic_step([[maybe_unused]]const CallInstruction& instruction, [[maybe_unused]]const AnnotationTracker& annotation_tracker)
{
    return std::vector<SymbolicStepAnnotation>{};
}

std::vector<SymbolicStepAnnotation> symbolic_step([[maybe_unused]]const ConditionalBranchInstruction& instruction, [[maybe_unused]]const AnnotationTracker& annotation_tracker)
{
    return std::vector<SymbolicStepAnnotation>{};
}

std::vector<SymbolicStepAnnotation> symbolic_step([[maybe_unused]]const LoadInstruction& instruction, [[maybe_unused]]const AnnotationTracker& annotation_tracker)
{
    std::vector<variant_operand> operands = instruction.get_operands();

    variant_annotation annotation_dest = get_operand_annotation(operands.at(0), annotation_tracker);   
    variant_annotation annotation_addr = get_operand_annotation(operands.at(1), annotation_tracker);
    variant_annotation annotation_offset = get_operand_annotation(operands.at(2), annotation_tracker);

    if(annotation_is_pointer(annotation_addr))
    {
        int32_t ptr_offset = get_current_expr_numeric(annotation_offset);
        ptr_offset = normalize_offset_by_data_width(ptr_offset);
        annotation_dest = create_variable_annotation(annotation_dest, get_pointer_annotation(annotation_addr).get_sexpr_at_offset(ptr_offset).get_current_expression());
    }
    else if(annotation_is_memory(annotation_addr) && (is_current_expr_numeric(annotation_addr)) && annotation_is_nil(annotation_offset))
    {
        annotation_dest = annotation_tracker.get_annotation_from_stack(get_current_expr_numeric(annotation_addr));
    }
    else if(annotation_is_memory(annotation_addr) && annotation_is_nil(annotation_offset))
    {
        GiNaC::ex expr = get_current_expr(annotation_addr);
        std::set<GiNaC::ex, GiNaC::ex_is_less> symbols = collect_symbols(expr);
        assert(symbols.size() <= 1);

        annotation_dest = VariableAnnotation(Sexpr(*symbols.begin()));
    }
    else if(annotation_is_memory(annotation_addr) && (is_current_expr_numeric(annotation_offset)))
    {
        annotation_dest = annotation_tracker.get_annotation_from_stack(get_current_expr_numeric(annotation_offset)); 
    }
    else if(annotation_is_array(annotation_addr))
    {
        assert(false);
    }
    else if(annotation_is_datasect(annotation_addr))
    {
        GiNaC::ex expr = get_current_expr(annotation_addr);
        std::set<GiNaC::ex, GiNaC::ex_is_less> symbols = collect_symbols(expr);
        assert(symbols.size() <= 1);
        annotation_dest = VariableAnnotation(Sexpr(*symbols.begin()));
    }
    else
    {
        assert(false);
    }

    std::vector<SymbolicStepAnnotation> collected_annotations;

    //hidden shadow registers
    collected_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, VIRTUAL_LOAD_SHADOW_REGISTER, annotation_dest, OpType::DEST));
    collected_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, VIRTUAL_LOAD_STORE_SHADOW_REGISTER, annotation_dest, OpType::DEST));

    if(operand_is_register(operands.at(1)))
    {
        collected_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, get_register_operand(operands.at(1)).get_data(), annotation_addr, OpType::SRC));
    }

    if(operand_is_register(operands.at(2)))
    {
        collected_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, get_register_operand(operands.at(2)).get_data(), annotation_offset, OpType::SRC));
    }

    collected_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, get_register_operand(operands.at(0)).get_data(), annotation_dest, OpType::DEST));
    
    return collected_annotations; 
}

std::vector<SymbolicStepAnnotation> symbolic_step([[maybe_unused]]const LoadDataInstruction& instruction, [[maybe_unused]]const AnnotationTracker& annotation_tracker)
{

    std::vector<variant_operand> operands = instruction.get_operands();
    variant_annotation annotation_dest = get_register_operand(operands.at(0)).get_data();   

    std::vector<SymbolicStepAnnotation> collected_annotations;

    //hidden shadow registers
    collected_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, VIRTUAL_LOAD_SHADOW_REGISTER, annotation_dest, OpType::DEST));
    collected_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, VIRTUAL_LOAD_STORE_SHADOW_REGISTER, annotation_dest, OpType::DEST));
    
    collected_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, get_register_operand(operands.at(0)).get_data(), create_datasect_annotation(annotation_dest, 0), OpType::DEST));

    return collected_annotations; 
}

std::vector<SymbolicStepAnnotation> symbolic_step([[maybe_unused]]const ReturnInstruction& instruction, [[maybe_unused]]const AnnotationTracker& annotation_tracker)
{
    return std::vector<SymbolicStepAnnotation>{};
}

std::vector<SymbolicStepAnnotation> symbolic_step([[maybe_unused]]const StackInstruction& instruction, [[maybe_unused]]const AnnotationTracker& annotation_tracker)
{
    return std::vector<SymbolicStepAnnotation>{};
}

std::vector<SymbolicStepAnnotation> symbolic_step([[maybe_unused]]const StoreInstruction& instruction, [[maybe_unused]]const AnnotationTracker& annotation_tracker)
{

    std::vector<SymbolicStepAnnotation> symbolic_step_annotations;

    std::vector<variant_operand> operands = instruction.get_operands();

    variant_annotation annotation_addr = get_operand_annotation(operands.at(0), annotation_tracker);
    variant_annotation annotation_value = get_operand_annotation(operands.at(1), annotation_tracker);
    variant_annotation annotation_offset = get_operand_annotation(operands.at(2), annotation_tracker);

    //hidden shadow registers
    symbolic_step_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, VIRTUAL_STORE_SHADOW_REGISTER, annotation_value, OpType::DEST));
    symbolic_step_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, VIRTUAL_LOAD_STORE_SHADOW_REGISTER, annotation_value, OpType::DEST));

    if(annotation_is_memory(annotation_addr) && (is_current_expr_numeric(annotation_addr)) && (is_current_expr_numeric(annotation_offset)))
    {
        symbolic_step_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::MEMORY, get_current_expr_numeric(annotation_addr) + get_current_expr_numeric(annotation_offset), annotation_value, OpType::DEST));
    }
    else if(annotation_is_memory(annotation_addr) && annotation_is_nil(annotation_offset))
    {
        symbolic_step_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::MEMORY, get_memory_annotation(annotation_addr).get_current_value(), annotation_value, OpType::DEST));
    }
    else if(annotation_is_pointer(annotation_addr))
    {
        annotation_addr = create_pointer_annotation(annotation_addr, std::vector<GiNaC::ex>{get_current_expr(annotation_value)});
        symbolic_step_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, get_register_operand(operands.at(0)).get_data(), annotation_addr, OpType::DEST));
        //TODO: if the destination is a virtual variable e.g. *_1 should we change the annotation of its origin as well? (e.g. _1 = b + 4) -> should b also change?
    }
    else if(annotation_is_array(annotation_addr))
    {
        assert(false);
    }
    else
    {
        assert(false);
    }

    if(operand_is_register(operands.at(1)))
    {
        symbolic_step_annotations.emplace_back(SymbolicStepAnnotation(SymbolicStepAnnotationLocation::REGISTER, get_register_operand(operands.at(1)).get_data(), annotation_value, OpType::SRC));
    }

    return symbolic_step_annotations;
}

std::vector<SymbolicStepAnnotation> symbolic_step([[maybe_unused]]const BranchExchangeInstruction& instruction, [[maybe_unused]]const AnnotationTracker& annotation_tracker)
{
    return std::vector<SymbolicStepAnnotation>{};
}

std::vector<SymbolicStepAnnotation> symbolic_step([[maybe_unused]]const UnconditionalJumpInstruction& instruction, [[maybe_unused]]const AnnotationTracker& annotation_tracker)
{
    return std::vector<SymbolicStepAnnotation>{};
}

template<typename T>
requires (std::same_as<T, NilAnnotation>)
variant_annotation virtual_annotation([[maybe_unused]]const T& annotation_dest, const variant_annotation& annotation_src) {
    return annotation_src;
}

template<typename T1, typename T2>
requires (std::same_as<T1, ArrayAnnotation> && std::same_as<T2, PointerAnnotation>)
variant_annotation virtual_annotation([[maybe_unused]]const T1& annotation_dest, [[maybe_unused]]const T2& annotation_src) {
    assert(false);
    return NilAnnotation();
}

template<typename T1, typename T2>
requires (std::same_as<T1, MemoryAnnotation> && std::same_as<T2, PointerAnnotation>)
variant_annotation virtual_annotation([[maybe_unused]]const T1& annotation_dest, [[maybe_unused]]const T2& annotaiton_src) {
    return NilAnnotation();
}

std::vector<SymbolicStepAnnotation> symbolic_step(const VirtualAnnotationInstruction& instruction, const AnnotationTracker& annotation_tracker)
{
    std::vector<SymbolicStepAnnotation> symbolic_step_annotation;

    std::vector<variant_operand> operands = instruction.get_operands();
    variant_annotation annotation_dest = get_operand_annotation(operands.at(0), annotation_tracker);
    variant_annotation annotation_src = get_operand_annotation(operands.at(1), annotation_tracker);

    switch(instruction.get_mnemonic())
    {
        case MNEMONIC::VINPUTANNOTATION:
        {
            symbolic_step_annotation.emplace_back(SymbolicStepAnnotationLocation::REGISTER, get_register_operand(operands.at(0)).get_data(), annotation_src, OpType::DEST);
            break;
        }
        case MNEMONIC::VCALLANNOTATION:
        {
            std::vector<Sexpr> sexprs = get_untied_annotation(annotation_src).get_sexprs();

            auto arguments_to_annotations = sexprs | std::views::transform([](const auto& t)
                                                                {
                                                                    return collect_symbols(t.get_current_expression());
                                                                })
                                                    | std::views::join
                                                    | std::views::transform([annotation_tracker](const auto& t)
                                                    {
                                                        std::string symbol_name = GiNaC::ex_to<GiNaC::symbol>(t).get_name();
                                                        
                                                        std::optional<std::pair<GiNaC::ex, GiNaC::ex>> argument_to_annotation = std::nullopt;
                                                        std::regex re("_[0-9]+$"); 
                                                        std::smatch match;
                                                        if(symbol_name.starts_with("r") && (!std::regex_search(symbol_name, match, re)))
                                                        {
                                                            uint32_t register_number = std::stoul(symbol_name.substr(1));
                                                            variant_annotation annotation = annotation_tracker.get_annotation(register_number);
                                                            GiNaC::ex expr;
                                                            if(annotation_is_memory(annotation))
                                                            {
                                                                assert(is_current_expr_numeric(annotation));
                                                                expr = get_current_expr(annotation_tracker.get_annotation_from_stack(get_current_expr_numeric(annotation)));
                                                            }
                                                            else
                                                            {
                                                                expr = get_current_expr(annotation);
                                                            }

                                                            argument_to_annotation = std::make_pair(t, expr);
                                                        }
                                                        return argument_to_annotation;
                                                    });

            std::vector<std::pair<GiNaC::ex, GiNaC::ex>> rename_map;
            for(const auto& opt_k_v: arguments_to_annotations)
            {
                if(!opt_k_v.has_value())
                {
                    continue;
                }
                rename_map.emplace_back(opt_k_v.value());
            }

            auto exprs_views = sexprs   | std::views::transform([](const auto& t)
                                                                {
                                                                    GiNaC::ex ex = t.get_current_expression();
                                                                    if(GiNaC::is_a<GiNaC::symbol>(ex) && GiNaC::ex_to<GiNaC::symbol>(ex).get_name().ends_with("comems_randomness"))
                                                                    {
                                                                        ex = make_symbol("comems_randomness_", std::to_string(get_fresh_randomness()));
                                                                    }
                                                                    return ex;
                                                                })
                                        | std::views::transform([rename_map](const auto& t)
                                                                {
                                                                    return remap_symbols(t, rename_map);
                                                                });

            std::vector<GiNaC::ex> exprs(exprs_views.begin(), exprs_views.end());

            if(annotation_is_array(annotation_dest))
            {
                symbolic_step_annotation.emplace_back(SymbolicStepAnnotationLocation::REGISTER, get_register_operand(operands.at(0)).get_data(), create_array_annotation(annotation_dest, exprs, get_array_annotation(annotation_dest).get_shape()), OpType::DEST);
            }
            else if(annotation_is_memory(annotation_dest))
            {
                uint32_t offset = 0;
                for(const auto& expr: exprs)
                {
                    symbolic_step_annotation.emplace_back(SymbolicStepAnnotationLocation::MEMORY,  get_memory_annotation(annotation_dest).get_current_value() + offset, VariableAnnotation(expr), OpType::DEST);
                    offset += 4;
                }
            }
            else if(annotation_is_pointer(annotation_dest))
            {
                symbolic_step_annotation.emplace_back(SymbolicStepAnnotationLocation::REGISTER,  get_register_operand(operands.at(0)).get_data(), create_pointer_annotation(annotation_dest, exprs), OpType::DEST);
            }
            else
            {
                assert(false);
            }
            break;
        }
        default: assert(false);
    }

    return symbolic_step_annotation;
}

bool evaluate_condition(const ConditionalBranchInstruction& instruction, const AnnotationTracker& annotation_tracker)
{
    std::vector<variant_operand> operands = instruction.get_operands();
    GiNaC::ex expression_src1 = get_current_expr(get_operand_annotation(operands.at(0), annotation_tracker));
    GiNaC::ex expression_src2 = get_current_expr(get_operand_annotation(operands.at(1), annotation_tracker));

    bool condition_satisfied = false;
    switch(instruction.get_mnemonic())
    {
        case MNEMONIC::JUMP_EQ:
        {
            condition_satisfied = expression_src1 == expression_src2;
            break;
        }
        case MNEMONIC::JUMP_GE:
        {
            condition_satisfied = expression_src1 >= expression_src2;
            break;
        }
        case MNEMONIC::JUMP_LE:
        {
            condition_satisfied = expression_src1 <= expression_src2;
            break;
        }
        default: throw std::runtime_error("unkown condition");
    }

    return condition_satisfied;
}

int32_t normalize_offset_by_data_width(int32_t offset, uint32_t width)
{
    return offset / width;
}

#include "../inc/annotation_v2/annotation.hpp"
#include "../../inc/parser/utils.hpp"
#include <numeric>
#include <functional>
#include <cassert>
#include <regex>

Sexpr::Sexpr() {}


Sexpr::Sexpr(GiNaC::ex sexpr) : m_sexpr(sexpr) {}

GiNaC::ex Sexpr::get_current_expression() const
{
    return this->m_sexpr; 
}



ArrayAnnotation::ArrayAnnotation(const std::vector<uint32> shape) : m_shape(shape)
{
    this->m_strides.resize(this->m_shape.size());

    std::exclusive_scan(shape.rbegin(), shape.rend(),
                        this->m_strides.rbegin(),   
                        1,                 
                        std::multiplies<>());

    uint32_t data_size = std::reduce(shape.begin(), shape.end(), 1, std::multiplies<>());
    this->m_data.resize(data_size);
}

ArrayAnnotation::ArrayAnnotation(const std::vector<uint32> shape, std::vector<Sexpr> sexpr) : m_shape(shape)
{
    this->m_strides.resize(this->m_shape.size());
    std::exclusive_scan(shape.rbegin(), shape.rend(),
                        this->m_strides.rbegin(),   
                        1,                 
                        std::multiplies<>());
    
    uint32_t data_size = std::reduce(shape.begin(), shape.end(), 1, std::multiplies<>());
    this->m_data.reserve(data_size);


    uint32_t data_repitition = std::reduce(shape.begin(), std::prev(shape.end()), 1, std::multiplies<>());
    for(uint32_t i = 0; i < data_repitition; ++i)
    {
        this->m_data.insert(this->m_data.end(), sexpr.begin(), sexpr.end());
    }
}

ArrayAnnotation::ArrayAnnotation(const ArrayAnnotation& other, std::vector<Sexpr> new_sexpr) : m_data(new_sexpr), m_shape(other.m_shape), m_strides(other.m_strides)
{

}


std::vector<Sexpr> ArrayAnnotation::get_sexprs_at_offset(const uint32_t offset) const
{
    std::vector<Sexpr> sexprs_stride_at_offset;
    std::copy(this->m_data.begin() + offset, this->m_data.begin() + offset + this->m_strides.at(0), std::back_inserter(sexprs_stride_at_offset));
    return sexprs_stride_at_offset;
    
}

std::vector<Sexpr> ArrayAnnotation::get_sexprs() const
{
    return this->m_data;
}

std::vector<uint32_t> ArrayAnnotation::get_shape() const
{
    return this->m_shape;
}



int32_t ConstAnnotation::get_current_value() const
{
    return GiNaC::ex_to<GiNaC::numeric>(this->m_data.get_current_expression()).to_int();
}

Sexpr ConstAnnotation::get_sexpr() const
{
    return this->m_data;
}

Sexpr DataSectAnnotation::get_sexpr() const
{
    return this->m_data;
}

int32_t MemoryAnnotation::get_current_value() const
{
    return GiNaC::ex_to<GiNaC::numeric>(this->m_data.get_current_expression()).to_int();
}

Sexpr MemoryAnnotation::get_sexpr() const
{
    return this->m_data;
}



PointerAnnotation::PointerAnnotation(uint32_t size)
{
    this->m_data.resize(size);
}

PointerAnnotation::PointerAnnotation(std::vector<Sexpr> sexpr) : m_data(sexpr) {}

Sexpr PointerAnnotation::get_sexpr_at_offset(int32_t offset) const
{
    return this->m_data.at(offset);
}

std::vector<Sexpr> PointerAnnotation::get_sexprs() const
{
    return this->m_data;
}

UntiedAnnotation::UntiedAnnotation(const std::vector<Sexpr>& data) : m_data(data)
{

}

std::vector<Sexpr> UntiedAnnotation::get_sexprs() const
{
    return this->m_data;
}

bool UntiedAnnotation::is_empty() const
{
    return this->m_data.empty();
}


VariableAnnotation::VariableAnnotation(Sexpr data): m_data(data) {}

Sexpr VariableAnnotation::get_sexpr() const
{
    return this->m_data;
}



GiNaC::symbol make_symbol(const std::string& name, const std::string& identifier)
{
    static std::unordered_map<std::string, GiNaC::symbol> table;
    auto [it, inserted] = table.emplace(name + identifier, GiNaC::symbol(name + identifier));
    return it->second;
}

std::vector<Sexpr> create_input_symbolic_expression(const std::string& name, const std::vector<std::string>& annotations)
{
    std::vector<Sexpr> sexpr;
    for(const auto& annotation: annotations)
    {
        if(annotation.at(0) == 'D')
        {
            sexpr.emplace_back(Sexpr(make_symbol(name,"_" + annotation.substr(1))));
        }
        else if((annotation.at(0) == 'R') && (annotation.size() == 1))
        {
            sexpr.emplace_back(Sexpr(make_symbol("", "comems_randomness")));
        }
        else if(annotation.at(0) == 'U')
        {
        }
        else if(annotation.starts_with("ARG")) //generation of expression might be too simple
        {
            std::regex token_re(R"(r\d+|[\+\-\*\\(\)])");
            std::sregex_iterator begin(name.begin(), name.end(), token_re);
            std::sregex_iterator end;

            std::vector<std::string> tokens;
            std::transform(begin, end, std::back_inserter(tokens), [](const std::smatch& m) { return m.str(); });

            GiNaC::ex expression = make_symbol(tokens.at(0), "");

            // Then alternate: operator, operand, operator, operand...
            for (uint32_t i = 1; i + 1 < tokens.size(); i += 2) 
            {
                std::string op = tokens[i];
                std::string rhs_token = tokens[i + 1];

                if (!rhs_token.starts_with("r"))
                {
                    throw std::runtime_error("Expected operand after operator");
                }

                GiNaC::ex rhs = make_symbol(rhs_token, "");

                if (op == "+")
                {
                    expression = expression + rhs;
                } 
                else if (op == "-") 
                {
                    expression = expression - rhs;
                }
                else if (op == "*")
                {
                    expression = expression * rhs;
                }
                else if (op == "/")
                {
                    expression = expression / rhs;
                }
                else 
                {
                    throw std::runtime_error("in create_input_symbolic_expression: unknown token " + op + " in handling arg<id> <op> arg<id> ");
                }
            }

            sexpr.emplace_back(expression);
        }
        else
        {
            assert(false);
        }
    }
    return sexpr;
}

variant_annotation create_input_annotation(const std::string& name, const std::string& type, const std::vector<std::string>& annotations)
{
    auto sexpr = create_input_symbolic_expression(name, annotations);

    if(type.find("pointer") != std::string::npos)
    {
        PointerAnnotation pointer_annotation(sexpr);
        return pointer_annotation;
    }
    if(type.find("array") != std::string::npos)
    {
        std::string string_dimensions = get_string_dimensions(type);
        std::vector<uint32_t> shape = get_multiple_array_dimensions(string_dimensions);
        ArrayAnnotation array_annotation(shape, sexpr);
        return array_annotation;
    }
    assert(false);
}

UntiedAnnotation create_untied_annotation(const std::string& name, const std::vector<std::string>& annotations)
{
    auto sexpr = create_input_symbolic_expression(name, annotations);

    return UntiedAnnotation(sexpr);
}

bool annotation_is_array(const variant_annotation& annotation)
{
    return std::holds_alternative<ArrayAnnotation>(annotation);
}

bool annotation_is_datasect(const variant_annotation& annotation)
{
    return std::holds_alternative<DataSectAnnotation>(annotation);
}

bool annotation_is_constant(const variant_annotation& annotation)
{
    return std::holds_alternative<ConstAnnotation>(annotation);
}

bool annotation_is_nil(const variant_annotation& annotation)
{
    return std::holds_alternative<NilAnnotation>(annotation);
}

bool annotation_is_memory(const variant_annotation& annotation)
{
    return std::holds_alternative<MemoryAnnotation>(annotation);
}

bool annotation_is_pointer(const variant_annotation& annotation)
{
    return std::holds_alternative<PointerAnnotation>(annotation);
}

bool annotation_is_variable(const variant_annotation& annotation)
{
    return std::holds_alternative<VariableAnnotation>(annotation);
}

bool annotation_is_critical(const variant_annotation& annotation)
{
    return annotation_is_variable(annotation) && (!is_current_expr_numeric(annotation));
}


ArrayAnnotation get_array_annotation(const variant_annotation& annotation)
{
    return std::get<ArrayAnnotation>(annotation);
}

ConstAnnotation get_const_annotation(const variant_annotation& annotation)
{
    return std::get<ConstAnnotation>(annotation);
}

DataSectAnnotation get_datasect_annotation(const variant_annotation& annotation)
{
    return std::get<DataSectAnnotation>(annotation);
}

MemoryAnnotation get_memory_annotation(const variant_annotation& annotation)
{
    return std::get<MemoryAnnotation>(annotation);
}


PointerAnnotation get_pointer_annotation(const variant_annotation& annotation)
{
    return std::get<PointerAnnotation>(annotation);
}

UntiedAnnotation get_untied_annotation(const variant_annotation& annotation)
{
    return std::get<UntiedAnnotation>(annotation);
}


VariableAnnotation get_variable_annotation(const variant_annotation& annotation)
{
    return std::get<VariableAnnotation>(annotation);
}

ArrayAnnotation create_array_annotation([[maybe_unused]]const variant_annotation& annotation, const std::vector<GiNaC::ex>& new_expression, const std::vector<uint32_t> new_shape)
{
    std::vector<Sexpr> array_expressions;

    for(const auto& new_expr: new_expression)
    {
        array_expressions.emplace_back(Sexpr(new_expr));
    }
    return ArrayAnnotation(new_shape, array_expressions);

}

DataSectAnnotation create_datasect_annotation([[maybe_unused]]const variant_annotation& annotation, const GiNaC::ex& new_expression)
{
    return DataSectAnnotation(Sexpr(new_expression));

}

MemoryAnnotation create_memory_annotation([[maybe_unused]]const variant_annotation& annotation, const GiNaC::ex& new_expression)
{
    return MemoryAnnotation(Sexpr(new_expression));
}


PointerAnnotation create_pointer_annotation(const variant_annotation& annotation, const std::vector<GiNaC::ex>& new_expression)
{
    std::vector<Sexpr> pointer_expressions;

    for(const auto& new_expr: new_expression)
    {
        pointer_expressions.emplace_back(Sexpr(new_expr));
    }

    if(annotation_is_nil(annotation))
    {
        return PointerAnnotation(pointer_expressions);
    }

    std::vector<Sexpr> current_sexprs = get_pointer_annotation(annotation).get_sexprs();
    if (current_sexprs.size() > pointer_expressions.size()) {
        pointer_expressions.insert(pointer_expressions.end(), current_sexprs.begin() + pointer_expressions.size(), current_sexprs.end());
    }
    return PointerAnnotation(pointer_expressions);
}

VariableAnnotation create_variable_annotation([[maybe_unused]]const variant_annotation& annotation, const GiNaC::ex& new_expression)
{
    return VariableAnnotation(Sexpr(new_expression));
}



GiNaC::ex get_current_expr(const variant_annotation& annotation)
{
    GiNaC::ex expression;
    std::visit([&expression](auto&& arg) 
    {
        using T = std::decay_t<decltype(arg)>;
        
        if constexpr (std::is_same_v<T, VariableAnnotation> || std::is_same_v<T, ConstAnnotation> || std::is_same_v<T, MemoryAnnotation> || std::is_same_v<T, DataSectAnnotation>) 
        {
            expression = arg.get_sexpr().get_current_expression();
        }
        else if constexpr (std::is_same_v<T, PointerAnnotation>)
        {
            expression = arg.get_sexpr_at_offset(0).get_current_expression();
        }
        else if constexpr (std::is_same_v<T, NilAnnotation>)
        {
            expression = 0;
        }
        else
        {
            throw std::runtime_error("can not get current expression of array or pointer annotation");
        }
    }, annotation);

    return expression;
}

bool is_current_expr_numeric(const variant_annotation& annotation)
{
    bool is_numeric = std::visit([](auto&& arg) 
    {
        using T = std::decay_t<decltype(arg)>;
        
        if constexpr (std::is_same_v<T, VariableAnnotation> || std::is_same_v<T, ConstAnnotation> || std::is_same_v<T, MemoryAnnotation>) 
        {
            return arg.get_sexpr().get_current_expression().info(GiNaC::info_flags::numeric);
        }
        else
        {
            return false;
        }
    }, annotation);

    return is_numeric;
}

#ifndef ANNOTATIONV2_HPP
#define ANNOTATIONV2_HPP

#include <ginac/ginac.h>
#include <stdlib.h>
#include <vector>
#include <variant>
#include <concepts>
#include <ranges>

// Concept: can be streamed to std::ostream
template<typename T>
concept Streamable = requires(T a, std::ostream& os) {
    { os << a } -> std::same_as<std::ostream&>;
};

// Concept: has a member print() method
template<typename T>
concept HasPrint = requires(T a) {
    { a.print() } -> std::same_as<void>;
};

namespace annotation_utility
{
    // Single object
    template<typename T>
    void print(const T& obj) {
        if constexpr (HasPrint<T>) {
            obj.print();
        } else if constexpr (Streamable<T>) {
            std::cout << obj;
        } else {
            static_assert(HasPrint<T> || Streamable<T>, "Type is not printable!");
        }
    }

    // Vector specialization
    template<typename T>
    void print(const std::vector<T>& vec) {
        for (auto cit = vec.cbegin(); cit != vec.cend(); ++cit) {
            print(*cit);   // recursively call single-object print
            if(std::next(cit) != vec.cend())
            {
                std::cout << ",";
            }
        }
    }


    template<typename... Ts>
    void print_variant(const std::variant<Ts...>& var) {
        std::visit([](const auto& inner) {
            annotation_utility::print(inner);
        }, var);
    }
}


class Sexpr
{
    public:
        Sexpr(GiNaC::ex sexpr);
        Sexpr();
        GiNaC::ex get_current_expression() const;
        void print() const
        {
            std::cout << this->m_sexpr;
        }
    private:
        GiNaC::ex m_sexpr;
};

class ArrayAnnotation
{
    public:
        ArrayAnnotation(const std::vector<uint32_t> shape);
        ArrayAnnotation(const std::vector<uint32> shape, std::vector<Sexpr> sexpr);
        ArrayAnnotation(const ArrayAnnotation& other, std::vector<Sexpr> new_sexpr);
        void print() const
        {
            std::cout << "Arr{";
            annotation_utility::print(this->m_data);
            std::cout << "}";
        }
        std::vector<Sexpr> get_sexprs_at_offset(const uint32_t offset) const;
        std::vector<Sexpr> get_sexprs() const;
        std::vector<uint32_t> get_shape() const;
    private:
        std::vector<Sexpr> m_data;  //array has a flat vector of expressions
        std::vector<uint32_t> m_shape;
        std::vector<uint32_t> m_strides;
};

class ConstAnnotation
{
    public: 
        explicit ConstAnnotation(int32_t data) : m_data(Sexpr(GiNaC::numeric(data))) {};
        int32_t get_current_value() const;
        Sexpr get_sexpr() const;
        void print() const
        {
            std::cout << "Const{";
            annotation_utility::print(this->m_data);
            std::cout << "}";
        }
    private:
        Sexpr m_data;
};

class DataSectAnnotation
{
    public: 
        explicit DataSectAnnotation(Sexpr data) : m_data(data) {}
        Sexpr get_sexpr() const;
        void print() const
        {
            std::cout << "Data{";
            annotation_utility::print(this->m_data);
            std::cout << "}";
        }
    private:
        Sexpr m_data;
};

class MemoryAnnotation
{
    public: 
        explicit MemoryAnnotation(int32_t data) : m_data(Sexpr(GiNaC::numeric(data))) {};
        explicit MemoryAnnotation(Sexpr data) : m_data(data) {}

        int32_t get_current_value() const;
        Sexpr get_sexpr() const;
        void print() const
        {
            std::cout << "Stack{";
            annotation_utility::print(this->m_data);
            std::cout << "}";
        }
    private:
        Sexpr m_data;
};

class NilAnnotation
{
    private:

    public:
        void print() const
        {
            std::cout << "Nil{}";
        }
};

class PointerAnnotation
{
    public:
        explicit PointerAnnotation(){};
        PointerAnnotation(uint32_t size);
        PointerAnnotation(std::vector<Sexpr> data);
        Sexpr get_sexpr_at_offset(int32_t offset) const;
        std::vector<Sexpr> get_sexprs() const;
        void print() const
        {
            std::cout << "Ptr{";
            annotation_utility::print(this->m_data);
            std::cout << "}";
        }
    private:
        std::vector<Sexpr> m_data; //pointer has a vector of expressions
};

class UntiedAnnotation
{
    public:
        UntiedAnnotation(const std::vector<Sexpr>& data);
        std::vector<Sexpr> get_sexprs() const;
        bool is_empty() const;
        void print() const
        {
            std::cout << "Untied{";
            annotation_utility::print(this->m_data);
            std::cout << "}";
        }
    private:
        std::vector<Sexpr> m_data;
};


class VariableAnnotation
{
    public: 
        VariableAnnotation(Sexpr data);
        Sexpr get_sexpr() const;
        void print() const
        {
            std::cout << "Var{";
            annotation_utility::print(this->m_data);
            std::cout << "}";
        }
    private:
        Sexpr m_data;
};

using variant_annotation = std::variant<NilAnnotation, ArrayAnnotation, ConstAnnotation, DataSectAnnotation, MemoryAnnotation, PointerAnnotation, UntiedAnnotation, VariableAnnotation>;


variant_annotation create_input_annotation(const std::string& name, const std::string& type, const std::vector<std::string>& annotations);
UntiedAnnotation create_untied_annotation(const std::string& name, const std::vector<std::string>& annotations);

GiNaC::symbol make_symbol(const std::string& name, const std::string& identifier);


bool annotation_is_array(const variant_annotation& annotation);
bool annotation_is_constant(const variant_annotation& annotation);
bool annotation_is_datasect(const variant_annotation& annotation);
bool annotation_is_memory(const variant_annotation& annotation);
bool annotation_is_nil(const variant_annotation& annotation);
bool annotation_is_pointer(const variant_annotation& annotation);
bool annotation_is_variable(const variant_annotation& annotation);

bool annotation_is_critical(const variant_annotation& annotation);

ArrayAnnotation get_array_annotation(const variant_annotation& annotation);
ConstAnnotation get_const_annotation(const variant_annotation& annotation);
DataSectAnnotation get_datasect_annotation(const variant_annotation& annotation);
MemoryAnnotation get_memory_annotation(const variant_annotation& annotation);
PointerAnnotation get_pointer_annotation(const variant_annotation& annotation);
UntiedAnnotation get_untied_annotation(const variant_annotation& annotation);
VariableAnnotation get_variable_annotation(const variant_annotation& annotation);

ArrayAnnotation create_array_annotation(const variant_annotation& annotation, const std::vector<GiNaC::ex>& new_expression, std::vector<uint32_t> shape);
DataSectAnnotation create_datasect_annotation(const variant_annotation& annotation, const GiNaC::ex& new_expression);
PointerAnnotation create_pointer_annotation(const variant_annotation& annotation, const std::vector<GiNaC::ex>& new_expression);
VariableAnnotation create_variable_annotation(const variant_annotation& annotation, const GiNaC::ex& new_expression);
MemoryAnnotation create_memory_annotation(const variant_annotation& annotation, const GiNaC::ex& new_expression);

GiNaC::ex get_current_expr(const variant_annotation& annotation);
bool is_current_expr_numeric(const variant_annotation& annotation);


#endif
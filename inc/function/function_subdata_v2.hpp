#ifndef FUNCTION_SUBDATA_V2_HPP
#define FUNCTION_SUBDATA_V2_HPP

#include <string>
#include <vector>
#include <stdint.h>
#include <unordered_map>

enum class DATA_SIZE
{
    BYTE = 1,
    HALFWORD = 2,
    WORD = 4
};

enum class SIGNEDNESS
{
    UNSIGNED,
    SIGNED
};


struct VariableMeta
{
    std::string name;
    DATA_SIZE data_size;
    SIGNEDNESS signedness;
};


struct FunctionDescription
{
    explicit FunctionDescription(const std::string& name) : m_name(name) {}
    const std::string m_name;
};

struct FunctionInputs
{
    explicit FunctionInputs(const std::vector<std::string>& names, const std::vector<std::string>& types, const std::vector<uint32_t>& amount_elts, const std::vector<std::vector<std::string>>& annotations): m_names(names), m_types(types), m_amount_elts(amount_elts), m_annotations(annotations) {}
    const std::vector<std::string> m_names;
    const std::vector<std::string> m_types;
    const std::vector<uint32_t> m_amount_elts;
    const std::vector<std::vector<std::string>> m_annotations;
};

struct FunctionInternalArgument
{
    explicit FunctionInternalArgument(const std::string& type, const uint32_t amount_elts, const std::vector<std::string>& annotation) : m_type(type), m_amount_elts(amount_elts), m_annotation(annotation) {}
    const std::string m_type;
    const uint32_t m_amount_elts;
    const std::vector<std::string> m_annotation;

};

struct FunctionInternalReturn
{

};

struct FunctionInternalCalls
{
    FunctionInternalCalls(const std::unordered_map<std::string, std::pair<std::vector<FunctionInternalArgument>, FunctionInternalReturn>>& internal_calls): m_internal_calls(internal_calls) {}
    const std::unordered_map<std::string, std::pair<std::vector<FunctionInternalArgument>, FunctionInternalReturn>> m_internal_calls;
};

/**
 * @brief map of data field name (without any array indices) to data field elements
 * 
 */
struct FunctionData
{
    std::unordered_map<std::string, std::string> m_data_section;
    void add_data(const std::string& name, const std::string& data);
    bool contains(const std::string& name) const;
};

/**
 * @brief contains mappings from each input and operand in instruction to virtual register
 * 
 */
class FunctionVariables
{

    public:
        FunctionVariables(const std::vector<VariableMeta>& variable_metas, const std::vector<std::vector<std::string>>& operands, const FunctionInputs& function_inputs);
        uint32_t get_virtual_register_by_name(const std::string& name) const;
        std::string get_name_by_virtual_register(const uint32_t virtual_register) const;
        DATA_SIZE get_data_size_by_name(const std::string& name) const;

        bool contains_name(const std::string& name) const;
        bool contains_register(const uint32_t virtual_register) const;
        
        void add_name_to_virtual_register(const std::string& name, const uint32_t virtual_register);
        void add_virtual_register_to_name(const uint32_t virtual_register, const std::string& name);
        void add_name_to_data_size(const std::string& name, const DATA_SIZE data_size);

    private:
        std::unordered_map<std::string, uint32_t> m_gimple_name_to_virtual_register;
        std::unordered_map<uint32_t, std::string> m_virtual_register_to_gimple_name;
        std::unordered_map<std::string, DATA_SIZE> m_gimple_name_to_data_size;
        std::unordered_map<std::string, SIGNEDNESS> m_gimple_name_to_signedness;
};



#endif
#ifndef REGISTER_HINT_HPP
#define REGISTER_HINT_HPP

#include <unordered_map>
#include <vector>
#include <stdint.h>
#include <variant>

#include "../../inc/register_allocation/live_interval_v2.hpp"

class Function;

class FixedHint
{
    public:
        explicit FixedHint(uint32_t hard_register) : m_hard_register(hard_register) {}
        uint32_t get_hard_register() const {return this->m_hard_register;}
    private:
        uint32_t m_hard_register;
};

class InputHint
{
    public:
        explicit InputHint(uint32_t hard_register) : m_hard_register(hard_register) {}
        uint32_t get_hard_register() const {return this->m_hard_register;}
    private:
        uint32_t m_hard_register;
};

class PartnerHint
{
    public:
        explicit PartnerHint(uint32_t partner_virtual_register, uint32_t instr_id) : m_partner_virtual_register(partner_virtual_register), m_instr_id(instr_id) {}
        bool is_instruction_id(const uint32_t instr_id) const {return this->m_instr_id == instr_id; }
        uint32_t get_partner_register() const {return this->m_partner_virtual_register;}
        uint32_t get_instr_id() const {return this->m_instr_id;}
        bool is_instr_id_smaller_than(uint32_t instr_id) const {return this->m_instr_id < instr_id;}

    private:
        uint32_t m_partner_virtual_register;
        uint32_t m_instr_id;
};


using variant_hint = std::variant<FixedHint, InputHint, PartnerHint>;

struct Hints
{
    void add_hint(const uint32_t virtual_register, const variant_hint& hint) { m_virtual_register_to_hints[virtual_register].emplace_back(hint);}
    void only_hint(const uint32_t virtual_register, const variant_hint& hint) { m_virtual_register_to_hints[virtual_register] = std::vector<variant_hint>{hint};}
    bool is_fixed(const uint32_t virtual_register) const;
    bool is_input(const uint32_t virtual_register) const;
    bool has_partner_hint(const uint32_t virtual_register) const;
    uint32_t get_fixed_hard_register_number(const uint32_t virtual_register) const;
    uint32_t get_input_hard_register_number(const uint32_t virtual_register) const;
    uint32_t get_partner_virtual_register_number_at(const uint32_t virtual_register, const uint32_t instruction_id) const;
    void split(uint32_t virtual_register, uint32_t new_virtual_register, uint32_t split_position);
    std::unordered_map<uint32_t, std::vector<variant_hint>> m_virtual_register_to_hints;

};

struct FunctionHints
{

    std::unordered_map<uint32_t, uint32_t> m_bb_header_id_to_loop_depth;
};


Hints compute_register_hints(const Function& function);
FunctionHints compute_function_hints(const Function& function);
std::vector<LivenessInterval> assign_fixed_intervals(std::vector<LivenessInterval>&& intervals, const Hints& hints);

#endif
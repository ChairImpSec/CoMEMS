#ifndef FUNCTION_STACK_HPP
#define FUNCTION_STACK_HPP

#include <stdint.h>
#include <map>
#include <string>
#include <vector>

class Stack
{
    public:
        explicit Stack() : m_stack_size(0) {}
        explicit Stack(uint32_t initial_stack_size) : m_stack_size(initial_stack_size) {}
        void update_stack(const std::string& name, const std::vector<uint32_t>& dimensions);    
        void update_stack(const std::string& name);    
        void update_stack(const uint32_t virtual_register); 
        void update_stack(const std::vector<uint32_t>& virtual_registers);    
        uint32_t get_stack_size() const;
        uint32_t get_stack_address_by_name(const std::string& name) const;
        uint32_t get_stack_address_by_register(const uint32_t virtual_register) const;
        std::vector<uint32_t> get_array_shape_by_name(const std::string& name) const;
        bool contains(const std::string& name) const;
    private:
        void increment_stack_size(uint32_t increment);
        
        uint32_t m_stack_size;
        std::map<uint32_t, uint32_t> m_register_to_stack_address; //key: virtual register, value: stack address
        std::map<std::string, uint32_t> m_name_to_stack_address; //key: variable name, value: stack address
};

#endif
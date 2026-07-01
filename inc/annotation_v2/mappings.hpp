#ifndef ANNOTATION_MAPPINGS_HPP
#define ANNOTATION_MAPPINGS_HPP

#include <unordered_map>
#include <string>
#include "annotation.hpp"

enum class SymbolicStepAnnotationLocation
{
    NIL,
    REGISTER,
    MEMORY
};

enum class OpType
{
    SRC,
    DEST
};

struct SymbolicStepAnnotation
{
    explicit SymbolicStepAnnotation(const SymbolicStepAnnotationLocation location, const uint32_t destination, const variant_annotation& annotation, const OpType optype) : m_location(location), m_destination(destination), m_annotation(annotation), m_optype(optype) {}
    SymbolicStepAnnotationLocation m_location;
    uint32_t                       m_destination;
    variant_annotation             m_annotation;
    OpType                         m_optype;
};

struct ChangedRegister
{
    explicit ChangedRegister(const uint32_t virtual_register, const uint32_t instr_id, const variant_annotation& annotation) : m_virtual(virtual_register), m_instr_id(instr_id), m_annotation(annotation) {}
    ChangedRegister with_physical(const uint32_t physical) { this->m_physical = physical; return *this; }
    uint32_t m_virtual;
    uint32_t m_instr_id;
    variant_annotation m_annotation;
    uint32_t m_physical;

};

struct ChangedMemory
{
    explicit ChangedMemory(const uint32_t memory_offset, const uint32_t instr_id, const variant_annotation& annotation) : m_virtual(memory_offset), m_instr_id(instr_id), m_annotation(annotation) {}
    ChangedMemory with_physical(const uint32_t physical) { this->m_physical = physical; return *this; }
    uint32_t m_virtual;
    uint32_t m_instr_id;
    variant_annotation m_annotation;
    uint32_t m_physical;

};

using Change = std::variant<ChangedRegister, ChangedMemory>;


class AnnotationTracker
{
    public:
        void add_virtual_register_to_annotation(const ChangedRegister changed_register);
        void add_stack_offset_to_annotation(const ChangedMemory changed_memory);

        void add_changed_register(const ChangedRegister changed_register);
        void add_changed_memory(const ChangedMemory changed_memory);

        variant_annotation get_annotation_from_stack(const uint32_t memory_offset) const;
        variant_annotation get_annotation(const uint32_t virtual_register) const;
        variant_annotation get_annotation(const int32_t constant) const;

        std::vector<Change> changes() const {return this->m_changes;}

        bool contains_stack_address_annotation(const uint32_t memory_offset) const;
        bool any_annotation_of_register_is_critical(const uint32_t virtual_register) const;
        bool last_annotation_of_register_is_critical(const uint32_t virtual_register) const;
        bool first_annotation_of_register_is_critical(const uint32_t virtual_register) const;
        void split(const uint32_t parent_virtual_register, const uint32_t child_virtual_register, const uint32_t split_position);
        void print() const 
        {
            std::cout << "register to annotation:" << std::endl;
            for(const auto& [k,v]: this->m_virtual_register_to_annotation)
            {
                std::cout << "r" << k << ": ";
                for(const auto& [instr_id, annotation] : v)
                {
                    std::cout << "(" << instr_id << " ";
                    annotation_utility::print_variant(annotation);
                    std::cout << ") ";
                }
                std::cout << std::endl;
            }

            std::cout << "stack offset to annotation:" << std::endl;
            for(const auto& [k,v]: this->m_stack_offset_to_annotation)
            {
                std::cout << "mem" << k << ": ";
                for(const auto& [instr_id, annotation] : v)
                {
                    std::cout << "(" << instr_id << " ";
                    annotation_utility::print_variant(annotation);
                    std::cout << ") ";
                }
                std::cout << std::endl;
            }
        }
    private:
        std::map<uint32_t, std::vector<std::pair<uint32_t, variant_annotation>>> m_virtual_register_to_annotation;
        std::map<uint32_t, std::vector<std::pair<uint32_t, variant_annotation>>> m_stack_offset_to_annotation;
        std::vector<Change> m_changes;
};

AnnotationTracker update_annotation_tracker(AnnotationTracker annotation_tracker, std::vector<SymbolicStepAnnotation> virtual_register_annotation_pairing, const uint32_t instr_id);

#endif
#include "../../inc/annotation_v2/mappings.hpp"
#include <cassert>

void AnnotationTracker::add_virtual_register_to_annotation(const ChangedRegister changed_register)
{
    auto [it, inserted] = this->m_virtual_register_to_annotation.try_emplace(changed_register.m_virtual);
    it->second.emplace_back(std::make_pair(changed_register.m_instr_id, changed_register.m_annotation));
}

void AnnotationTracker::add_stack_offset_to_annotation(const ChangedMemory changed_memory)
{
    auto [it, inserted] = this->m_stack_offset_to_annotation.try_emplace(changed_memory.m_virtual);
    it->second.emplace_back(std::make_pair(changed_memory.m_instr_id, changed_memory.m_annotation));
}

void AnnotationTracker::add_changed_register(const ChangedRegister changed_register)
{
    this->m_changes.emplace_back(changed_register);
}

void AnnotationTracker::add_changed_memory(const ChangedMemory changed_memory)
{
    this->m_changes.emplace_back(changed_memory);
}

variant_annotation AnnotationTracker::get_annotation(const uint32_t virtual_register) const
{
    auto it = this->m_virtual_register_to_annotation.find(virtual_register);
    if(it == this->m_virtual_register_to_annotation.end())
    {
        return NilAnnotation();
    }
    return std::get<1>(it->second.back());
}

variant_annotation AnnotationTracker::get_annotation(const int32_t constant) const
{
    return ConstAnnotation(constant);
}

bool AnnotationTracker::contains_stack_address_annotation(const uint32_t memory_offset) const
{
    return this->m_stack_offset_to_annotation.find(memory_offset) != this->m_stack_offset_to_annotation.end();
}

bool AnnotationTracker::any_annotation_of_register_is_critical(const uint32_t virtual_register) const
{
    std::vector<std::pair<uint32_t, variant_annotation>> annotations = this->m_virtual_register_to_annotation.find(virtual_register)->second;

    return std::any_of(annotations.cbegin(), annotations.cend(), [](const auto& t){return annotation_is_critical(std::get<1>(t));});
}

bool AnnotationTracker::last_annotation_of_register_is_critical(const uint32_t virtual_register) const
{
    std::pair<uint32_t, variant_annotation> annotation = this->m_virtual_register_to_annotation.find(virtual_register)->second.back();

    return annotation_is_critical(std::get<1>(annotation));
}

bool AnnotationTracker::first_annotation_of_register_is_critical(const uint32_t virtual_register) const
{
    std::pair<uint32_t, variant_annotation> annotation = this->m_virtual_register_to_annotation.find(virtual_register)->second.at(0);

    return annotation_is_critical(std::get<1>(annotation));
}

void AnnotationTracker::split(const uint32_t parent_virtual_register, const uint32_t child_virtual_register, const uint32_t split_position)
{
    auto it_parent = this->m_virtual_register_to_annotation.find(parent_virtual_register);
    assert(it_parent != this->m_virtual_register_to_annotation.end());

    std::vector<std::pair<uint32_t, variant_annotation>> annotations_after;
    std::copy_if(it_parent->second.cbegin(), it_parent->second.cend(), std::back_inserter(annotations_after), [split_position](const auto& t){return split_position < std::get<0>(t);});
    std::erase_if(it_parent->second, [split_position](const auto& t){return split_position < std::get<0>(t);});

    this->m_virtual_register_to_annotation.insert_or_assign(child_virtual_register, annotations_after);
}

variant_annotation AnnotationTracker::get_annotation_from_stack(const uint32_t memory_offset) const
{

    if(this->m_stack_offset_to_annotation.find(memory_offset) != this->m_stack_offset_to_annotation.end())
    {
        return std::get<1>(this->m_stack_offset_to_annotation.find(memory_offset)->second.back());
    }
    return NilAnnotation();
    
}

AnnotationTracker update_annotation_tracker(AnnotationTracker annotation_tracker, std::vector<SymbolicStepAnnotation> symbolic_step_annotations, const uint32_t instr_id)
{
    for(const auto& symbolic_step_annotation: symbolic_step_annotations)
    {
        switch(symbolic_step_annotation.m_location)
        {
            case SymbolicStepAnnotationLocation::MEMORY:
            {
                ChangedMemory changed_memory = ChangedMemory(symbolic_step_annotation.m_destination, instr_id, symbolic_step_annotation.m_annotation);
                annotation_tracker.add_stack_offset_to_annotation(changed_memory);
                if(symbolic_step_annotation.m_optype == OpType::DEST)
                {
                    annotation_tracker.add_changed_memory(changed_memory);
                }
                break;
            }
            case SymbolicStepAnnotationLocation::REGISTER:
            {

                ChangedRegister changed_register = ChangedRegister(symbolic_step_annotation.m_destination, instr_id, symbolic_step_annotation.m_annotation);

                annotation_tracker.add_virtual_register_to_annotation(changed_register);
                if(symbolic_step_annotation.m_optype == OpType::DEST)
                {
                    annotation_tracker.add_changed_register(changed_register);
                }
                break;
            }
            default: 
            {
                throw std::runtime_error("in update_annotation_tracker: location to update annotation is neither register nor memory. can not handle yet.");
            }
        }
    }
    
    return annotation_tracker;
}


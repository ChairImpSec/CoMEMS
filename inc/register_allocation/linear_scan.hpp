#ifndef LINEAR_SCAN_HPP
#define LINEAR_SCAN_HPP
#include <vector>
#include "live_interval_v2.hpp"
#include "../annotation_v2/mappings.hpp"
#include "register_hint.hpp"
#include <variant>

struct NoFreeAllocation
{

};

struct FullFreeAllocation
{
    explicit FullFreeAllocation(const uint32_t hard_register_number) : m_hard_register_number(hard_register_number) {}
    uint32_t m_hard_register_number;
};

struct PartialFreeAllocation
{
    explicit PartialFreeAllocation(const uint32_t hard_register_number, const uint32_t free_pos) : m_hard_register_number(hard_register_number), m_free_pos(free_pos) {}
    uint32_t m_hard_register_number;
    uint32_t m_free_pos;
};

using variant_free_allocation = std::variant<NoFreeAllocation, FullFreeAllocation, PartialFreeAllocation>;

struct NoBlockedAllocation
{

};

struct FullBlockedAllocation
{
    explicit FullBlockedAllocation(const uint32_t hard_register_number) : m_hard_register_number(hard_register_number) {}
    uint32_t m_hard_register_number;
};

struct PartialBlockedAllocation
{
    explicit PartialBlockedAllocation(const uint32_t hard_register_number, const uint32_t split_pos) : m_hard_register_number(hard_register_number), m_split_pos(split_pos) {}
    uint32_t m_hard_register_number;
    uint32_t m_split_pos;
};

using variant_blocked_allocation = std::variant<NoBlockedAllocation, FullBlockedAllocation, PartialBlockedAllocation>;



class LinearScanLists
{
    public:
        LinearScanLists(std::vector<LivenessInterval> liveness_intervals, const Hints& hints);
        bool unhandled_empty() const {return this->m_unhandled.empty(); };
        void update_lists();
        LivenessInterval get_next_interval_to_assign() {    
                                                            LivenessInterval next_interval = this->m_unhandled.at(0); 
                                                            this->m_unhandled.erase(this->m_unhandled.begin()); 
                                                            return next_interval; 
                                                        }
        std::vector<LivenessInterval> get_active() const { return this->m_active; };
        std::vector<LivenessInterval> get_inactive() const { return this->m_inactive; };
        void add_to_active(const LivenessInterval& liveness_interval);
        std::optional<uint32_t> get_virtual_register_of_physical_register(const uint32_t physical_register) const;
        std::vector<LivenessInterval> emit_handled() const;
        void add_to_unhandled(const LivenessInterval& liveness_interval);
        void add_to_handled(const LivenessInterval& liveness_interval);
        bool handled_contains(const uint32_t virtual_register) const;
        bool inactive_contains(const uint32_t virtual_register) const;
        LivenessInterval get_from_handled(const uint32_t virtual_register) const;
        LivenessInterval get_from_inactive(const uint32_t virtual_register) const;
        LivenessInterval get_from_active(const uint32_t virtual_register) const;
        std::vector<LivenessInterval> get_intersecting_active(const LivenessInterval& current);
        std::vector<LivenessInterval> get_intersecting_inactive(const LivenessInterval& current);
        void finalize();
    private:
        std::vector<LivenessInterval> m_unhandled;
        std::vector<LivenessInterval> m_active;
        std::vector<LivenessInterval> m_inactive;
        std::vector<LivenessInterval> m_handled;
        std::unordered_map<uint32_t, uint32_t> m_physical_register_to_virtual_register;
};


struct AllocateFree
{
    explicit AllocateFree(LinearScanLists maintenance_lists, LivenessInterval current, Hints hints, AnnotationTracker annotation_tracker) : m_maintenance_lists(maintenance_lists), m_current(current), m_hints(hints), m_annotation_tracker(annotation_tracker) {}
    LinearScanLists m_maintenance_lists;
    LivenessInterval m_current;
    Hints m_hints;
    AnnotationTracker m_annotation_tracker;
};

struct AllocateBlocked
{
    explicit AllocateBlocked(LinearScanLists maintenance_lists, LivenessInterval current, Hints hints, AnnotationTracker annotation_tracker): m_maintenance_lists(maintenance_lists), m_current(current), m_hints(hints), m_annotation_tracker(annotation_tracker) {}
    LinearScanLists m_maintenance_lists;
    LivenessInterval m_current;
    Hints m_hints;
    AnnotationTracker m_annotation_tracker;
};

std::vector<LivenessInterval> linear_scan_with_holes(std::vector<LivenessInterval> liveness_intervals, Hints allocation_hints, const FunctionHints& function_hints, AnnotationTracker annotation_tracker);

#endif
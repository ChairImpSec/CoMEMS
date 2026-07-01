#ifndef LIVE_INTERVAL_V2_HPP
#define LIVE_INTERVAL_V2_HPP

#include <vector>
#include <stdint.h>
#include "./range.hpp"
#include <set>
#include <optional>
#include <algorithm>

struct SplitInterval;

struct SplitRelation
{
    SplitRelation() : parent(std::nullopt), children(std::nullopt) {}
    std::optional<uint32_t> parent;
    std::optional<std::vector<uint32_t>> children;
};

class LivenessInterval
{
    public:
        LivenessInterval(const uint32_t virtual_register, const std::vector<Range>& ranges, const std::set<uint32_t>& use_points) : m_virtual_register(virtual_register), m_ranges(ranges), m_use_points(use_points), m_hard_register(std::nullopt), m_splits(SplitRelation()) {}  
        LivenessInterval(const uint32_t virtual_register, const std::vector<Range>& ranges, const std::set<uint32_t>& use_points, const SplitRelation& splits) : m_virtual_register(virtual_register), m_ranges(ranges), m_use_points(use_points), m_hard_register(std::nullopt), m_splits(splits) {}  
        LivenessInterval(const uint32_t virtual_register, const std::vector<Range>& ranges, const std::set<uint32_t>& use_points, const uint32_t hard_register) : m_virtual_register(virtual_register), m_ranges(ranges), m_use_points(use_points), m_hard_register(hard_register), m_splits(SplitRelation()) {}    
        friend bool operator<(const LivenessInterval& lhs, const LivenessInterval& rhs);
        bool covers(const LivenessInterval& other) const;
        bool covers(const uint32_t p) const;
        bool fully_after(const LivenessInterval& other) const;
        bool fully_after(const uint32_t p) const;
        uint32_t get_hard_register() const;
        std::optional<uint32_t> get_opt_hard_register() const;
        uint32_t get_virtual_register() const;
        std::optional<uint32_t> get_use_point_before_exclusive(const uint32_t point) const;
        std::optional<uint32_t> get_use_point_after_exclusive(const uint32_t point) const;
        std::optional<uint32_t> get_use_point_after_inclusive(const uint32_t point) const;
        std::optional<uint32_t> intersection_with(const LivenessInterval& other) const;
        LivenessInterval with_hard_register_number(const std::optional<uint32_t> hard_register) const;
        uint32_t get_start_id() const;
        uint32_t get_end_id() const;
        uint32_t get_start_use_point() const;
        uint32_t get_end_use_point() const;
        std::set<uint32_t> get_use_points()const {return this->m_use_points;}
        bool is_use_point(const uint32_t p) const {return std::find(this->m_use_points.begin(), this->m_use_points.end(), p) != this->m_use_points.end();}
        SplitInterval split(uint32_t split_position) const;
        void add_split_parent(const uint32_t virtual_register);
        void add_split_child(const uint32_t virtual_register);
        bool has_parent() const {return this->m_splits.parent.has_value();}
        bool has_children() const {return this->m_splits.children.has_value();}
        void rec_get_split_children(std::vector<uint32_t>& acc, const std::vector<LivenessInterval>& intervals) const;
    private:
        uint32_t m_virtual_register;
        std::vector<Range>      m_ranges;
        std::set<uint32_t>   m_use_points;
        std::optional<uint32_t> m_hard_register;
        SplitRelation       m_splits;
};

struct SplitInterval
{
    std::optional<LivenessInterval> interval_before_split_position;
    std::optional<LivenessInterval> interval_fully_in_memory;
    std::optional<LivenessInterval> interval_after_split_position;
};


#endif
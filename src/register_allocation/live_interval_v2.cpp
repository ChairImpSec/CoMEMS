#include "../../inc/register_allocation/live_interval_v2.hpp"
#include <algorithm>
#include <ranges>
#include "../../inc/function/utils.hpp"

bool operator<(const LivenessInterval& lhs, const LivenessInterval& rhs)
{
    return lhs.m_ranges.at(0).get_from() < rhs.m_ranges.at(0).get_from();
}


bool LivenessInterval::covers(const LivenessInterval& other) const
{
    uint32_t reference_position = other.m_ranges.at(0).get_from();
    for(const auto& range: this->m_ranges)
    {
        if(range.covers(reference_position))
        {
            return true;
        }
    }
    return false;
}

bool LivenessInterval::covers(const uint32_t p) const
{
    for(const auto& range: this->m_ranges)
    {
        if(range.covers(p))
        {
            return true;
        }
    }
    return false;
}

bool LivenessInterval::fully_after(const LivenessInterval& other) const
{
    uint32_t reference_position = other.m_ranges.at(0).get_from();
    return this->m_ranges.back().get_to() <= reference_position;
}

bool LivenessInterval::fully_after(const uint32_t p) const
{
    return this->m_ranges.back().get_to() <= p;
}

uint32_t LivenessInterval::get_hard_register() const
{
    return this->m_hard_register.value();
}

std::optional<uint32_t> LivenessInterval::get_opt_hard_register() const
{
    return this->m_hard_register;
}


uint32_t LivenessInterval::get_virtual_register() const
{
    return this->m_virtual_register;
}

std::optional<uint32_t> LivenessInterval::get_use_point_before_exclusive(const uint32_t point) const
{
    auto it = std::find_if(this->m_use_points.rbegin(), this->m_use_points.rend(), [point](const uint32_t& t){return t < point;});
    if(it == this->m_use_points.rend())
    {
        return 0;
    }
    return *it;
}

std::optional<uint32_t> LivenessInterval::get_use_point_after_exclusive(const uint32_t point) const
{
    auto it = std::find_if(this->m_use_points.cbegin(), this->m_use_points.cend(), [point](const uint32_t& t){return t > point;});
    if(it == this->m_use_points.cend())
    {
        return std::nullopt;
    }
    return *it;
}

std::optional<uint32_t> LivenessInterval::get_use_point_after_inclusive(const uint32_t point) const
{
    auto it = std::find_if(this->m_use_points.cbegin(), this->m_use_points.cend(), [point](const uint32_t& t){return t >= point;});
    if(it == this->m_use_points.cend())
    {
        return std::nullopt;
    }
    return *it;
}


std::optional<uint32_t> LivenessInterval::intersection_with(const LivenessInterval& other) const
{
    for(const auto& this_range: this->m_ranges)
    {
        for(const auto& other_range: other.m_ranges)
        {
            if(this_range.get_from() >= other_range.get_to())
            {
                continue;
            }

            if(this_range.get_to() <= other_range.get_from())
            {
                break;
            }

            if(this_range.covers(other_range.get_from()))
            {
                return other_range.get_from();
            }

            if(other_range.covers(this_range.get_from()))
            {
                return this_range.get_from();
            }
        }
    }

    return std::nullopt;
}

LivenessInterval LivenessInterval::with_hard_register_number(const std::optional<uint32_t> hard_register) const
{
    LivenessInterval copy = *this;
    copy.m_hard_register = hard_register;
    return copy;
}

uint32_t LivenessInterval::get_start_id() const
{
    return this->m_ranges.at(0).get_from();
}

uint32_t LivenessInterval::get_end_id() const
{
    return this->m_ranges.back().get_to();
}

uint32_t LivenessInterval::get_start_use_point() const
{
    return *this->m_use_points.begin();
}

uint32_t LivenessInterval::get_end_use_point() const
{
    return *this->m_use_points.rbegin();
}

SplitInterval LivenessInterval::split(uint32_t split_position) const
{
    std::optional<LivenessInterval> interval_before_split_position = std::nullopt;
    std::optional<LivenessInterval> interval_fully_in_memory = std::nullopt;
    std::optional<LivenessInterval> interval_after_split_position = std::nullopt;

    //create interval that comes before the split position
    std::vector<Range> ranges = this->m_ranges;
    std::set<uint32_t> use_points = this->m_use_points;


    std::set<uint32_t> use_points_before_split_pos;
    std::set<uint32_t> use_points_after_split_pos;
    std::copy_if(this->m_use_points.cbegin(), this->m_use_points.cend(), std::inserter(use_points_before_split_pos, use_points_before_split_pos.end()), [split_position](const auto& t){return t < split_position;});
    std::copy_if(this->m_use_points.cbegin(), this->m_use_points.cend(), std::inserter(use_points_after_split_pos, use_points_after_split_pos.end()), [split_position](const auto& t){return t > split_position;});


    std::vector<Range> ranges_before_split_pos;
    std::vector<Range> ranges_after_split_pos;
    std::copy_if(this->m_ranges.cbegin(), this->m_ranges.cend(), std::back_inserter(ranges_before_split_pos), [split_position](const auto& t){return t.get_to() <= split_position;});
    std::copy_if(this->m_ranges.cbegin(), this->m_ranges.cend(), std::back_inserter(ranges_after_split_pos), [split_position](const auto& t){return t.get_from() > split_position;});

    for(const auto& range: this->m_ranges | std::views::filter([split_position](const auto& t){return (t.get_from() < split_position) && (split_position < t.get_to());}))
    {
        ranges_before_split_pos.emplace_back(Range(range.get_from(), split_position));
        ranges_after_split_pos.insert(ranges_after_split_pos.begin(), Range(split_position, range.get_to()));
    }

    uint32_t virtual_register_number_fully_in_memory = get_fresh_virtual_register_number();

    if(use_points_after_split_pos.empty()) //early return when we do not have to split the later interval bc. no use point is following
    {
        interval_before_split_position = LivenessInterval(this->m_virtual_register, ranges_before_split_pos, use_points_before_split_pos, this->m_splits);
        interval_before_split_position.value().add_split_child(virtual_register_number_fully_in_memory);

        interval_fully_in_memory = LivenessInterval(virtual_register_number_fully_in_memory, ranges_after_split_pos, use_points_after_split_pos);
        interval_fully_in_memory.value().add_split_parent(this->m_virtual_register);

        return SplitInterval(interval_before_split_position, interval_fully_in_memory, interval_after_split_position);
    }   

    uint32_t first_use_point_after_split_pos = *use_points_after_split_pos.begin();
    std::vector<Range> ranges_fully_in_memory;
    std::copy_if(ranges_after_split_pos.cbegin(), ranges_after_split_pos.cend(), std::back_inserter(ranges_fully_in_memory), [first_use_point_after_split_pos](const auto& t){return t.get_to() < first_use_point_after_split_pos;});
    ranges_after_split_pos.erase(std::remove_if(ranges_after_split_pos.begin(), ranges_after_split_pos.end(), [first_use_point_after_split_pos](const auto& t){return t.get_to() < first_use_point_after_split_pos;}), ranges_after_split_pos.end());
    
    Range first_range_after_split_pos = ranges_after_split_pos.at(0);
    if((first_range_after_split_pos.get_from() < first_use_point_after_split_pos)  && (first_use_point_after_split_pos <= first_range_after_split_pos.get_to()))
    {
        ranges_fully_in_memory.emplace_back(Range(first_range_after_split_pos.get_from(), first_use_point_after_split_pos - 1));
        ranges_after_split_pos.at(0).set_from(first_use_point_after_split_pos - 1);
    }

    uint32_t virtual_register_number_after_split_pos = get_fresh_virtual_register_number();
    interval_before_split_position = LivenessInterval(this->m_virtual_register, ranges_before_split_pos, use_points_before_split_pos, this->m_splits);
    interval_before_split_position.value().add_split_child(virtual_register_number_fully_in_memory);
    interval_before_split_position.value().add_split_child(virtual_register_number_after_split_pos);

    interval_fully_in_memory = LivenessInterval(virtual_register_number_fully_in_memory, ranges_fully_in_memory, std::set<uint32_t>{});
    interval_fully_in_memory.value().add_split_parent(this->m_virtual_register);


    interval_after_split_position = LivenessInterval(virtual_register_number_after_split_pos, ranges_after_split_pos, use_points_after_split_pos);
    interval_after_split_position.value().add_split_parent(this->m_virtual_register);

    return SplitInterval(interval_before_split_position, interval_fully_in_memory, interval_after_split_position);
}

void LivenessInterval::add_split_parent(const uint32_t virtual_register)
{
    this->m_splits.parent = virtual_register;
}

void LivenessInterval::add_split_child(const uint32_t virtual_register)
{
    if(!this->m_splits.children.has_value())
    {
        this->m_splits.children.emplace();
    }
    this->m_splits.children.value().emplace_back(virtual_register);

}

void LivenessInterval::rec_get_split_children(std::vector<uint32_t>& acc, const std::vector<LivenessInterval>& intervals) const
{

    acc.emplace_back(this->m_virtual_register);

    if(!this->has_children())
    {
        return;
    }


    for(const auto child_register_number: this->m_splits.children.value())
    {
        LivenessInterval child_interval = *std::find_if(intervals.cbegin(), intervals.cend(), [child_register_number](const auto& t){return t.get_virtual_register() == child_register_number;});
        child_interval.rec_get_split_children(acc, intervals);
    }

}


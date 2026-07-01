#include "../../inc/register_allocation/linear_scan.hpp"
#include "../../inc/function/architectural_constraints/Armv6m.hpp"
#include <cassert>

variant_free_allocation try_allocate_free(const AllocateFree& data);
variant_blocked_allocation allocate_blocked(const AllocateBlocked& data);
uint32_t find_optimal_split_position(const uint32_t upper_bound, const uint32_t lower_bound, const FunctionHints& function_hints);

LinearScanLists::LinearScanLists(std::vector<LivenessInterval> liveness_intervals, const Hints& hints)
{
    std::sort(liveness_intervals.begin(), liveness_intervals.end());
    for(const auto& liveness_interval: liveness_intervals)
    {
        if(hints.is_fixed(liveness_interval.get_virtual_register()))
        {
            this->m_inactive.emplace_back(liveness_interval);
        }
        else
        {
            this->m_unhandled.emplace_back(liveness_interval);
        }
    }
}

void LinearScanLists::update_lists()
{
    LivenessInterval next_interval = this->m_unhandled.at(0);

    auto mid = std::partition(this->m_active.begin(), this->m_active.end(), [next_interval](const auto& t) { return t.covers(next_interval); });
    std::move(mid, this->m_active.end(), std::back_inserter(this->m_inactive));
    this->m_active.erase(mid, this->m_active.end());

    mid = std::partition(this->m_active.begin(), this->m_active.end(), [next_interval](const auto& t) { return !t.fully_after(next_interval); }); 
    std::move(mid, this->m_active.end(), std::back_inserter(this->m_handled));
    this->m_active.erase(mid, this->m_active.end());


    mid = std::partition(this->m_inactive.begin(), this->m_inactive.end(), [next_interval](const auto& t) { return !t.covers(next_interval); }); 
    std::move(mid, this->m_inactive.end(), std::back_inserter(this->m_active));
    this->m_inactive.erase(mid, this->m_inactive.end());

    mid = std::partition(this->m_inactive.begin(), this->m_inactive.end(), [next_interval](const auto& t) { return !t.fully_after(next_interval); }); 
    std::move(mid, this->m_inactive.end(), std::back_inserter(this->m_handled));
    this->m_inactive.erase(mid, this->m_inactive.end());
}


void LinearScanLists::add_to_active(const LivenessInterval& liveness_interval)
{
    this->m_active.emplace_back(liveness_interval);
    this->m_physical_register_to_virtual_register.insert_or_assign(liveness_interval.get_hard_register(), liveness_interval.get_virtual_register());
}

std::optional<uint32_t> LinearScanLists::get_virtual_register_of_physical_register(const uint32_t physical_register) const
{

    auto it = this->m_physical_register_to_virtual_register.find(physical_register);
    if(it == this->m_physical_register_to_virtual_register.end())
    {
        return std::nullopt;
    }
    return it->second;
}

std::vector<LivenessInterval> LinearScanLists::emit_handled() const
{
    return this->m_handled;
}

void LinearScanLists::add_to_unhandled(const LivenessInterval& liveness_interval)
{
    auto it = std::lower_bound(this->m_unhandled.begin(), this->m_unhandled.end(), liveness_interval);
    this->m_unhandled.insert(it, liveness_interval);
}

void LinearScanLists::add_to_handled(const LivenessInterval& liveness_interval)
{
    this->m_handled.emplace_back(liveness_interval);
}


bool LinearScanLists::handled_contains(const uint32_t virtual_register) const
{
    return std::find_if(this->m_handled.cbegin(), this->m_handled.cend(), [virtual_register](const auto& t){return t.get_virtual_register() == virtual_register;}) != this->m_handled.cend();
}

bool LinearScanLists::inactive_contains(const uint32_t virtual_register) const
{
    return std::find_if(this->m_inactive.cbegin(), this->m_inactive.cend(), [virtual_register](const auto& t){return t.get_virtual_register() == virtual_register;}) != this->m_inactive.cend();
}


LivenessInterval LinearScanLists::get_from_handled(const uint32_t virtual_register) const
{
    return *std::find_if(this->m_handled.cbegin(), this->m_handled.cend(), [virtual_register](const auto& t){return t.get_virtual_register() == virtual_register;});
}

LivenessInterval LinearScanLists::get_from_inactive(const uint32_t virtual_register) const
{
    return *std::find_if(this->m_inactive.cbegin(), this->m_inactive.cend(), [virtual_register](const auto& t){return t.get_virtual_register() == virtual_register;});
}

LivenessInterval LinearScanLists::get_from_active(const uint32_t virtual_register) const
{
    return *std::find_if(this->m_active.cbegin(), this->m_active.cend(), [virtual_register](const auto& t){return t.get_virtual_register() == virtual_register;});
}

std::vector<LivenessInterval> LinearScanLists::get_intersecting_active(const LivenessInterval& current)
{
    std::vector<LivenessInterval> intersecting_for_reg;

    auto it = std::remove_if(this->m_active.begin(), this->m_active.end(),
        [current, &intersecting_for_reg](auto& t){
            if ((t.get_hard_register() == current.get_hard_register()) && (t.intersection_with(current).has_value()) && (t.get_virtual_register() != current.get_virtual_register())) {
                intersecting_for_reg.emplace_back(std::move(t));
                return true;    // remove from original
            }
            return false;
        });

    this->m_active.erase(it, this->m_active.end());   // finalize removals

    return intersecting_for_reg;

}

std::vector<LivenessInterval> LinearScanLists::get_intersecting_inactive(const LivenessInterval& current)
{
    std::vector<LivenessInterval> intersecting_for_reg;

    auto it = std::remove_if(this->m_inactive.begin(), this->m_inactive.end(),
        [current, &intersecting_for_reg](auto& t){
            if ((t.get_hard_register() == current.get_hard_register()) && (t.intersection_with(current).has_value()) && (t.get_virtual_register() != current.get_virtual_register())) {
                intersecting_for_reg.emplace_back(std::move(t));
                return true;    // remove from original
            }
            return false;
        });

    this->m_inactive.erase(it, this->m_inactive.end());   // finalize removals
    
    return intersecting_for_reg;
}


void LinearScanLists::finalize()
{
    std::ranges::copy(this->m_active.begin(), this->m_active.end(), std::back_inserter(this->m_handled));
    std::ranges::copy(this->m_inactive.begin(), this->m_inactive.end(), std::back_inserter(this->m_handled));

}




std::vector<LivenessInterval> linear_scan_with_holes(std::vector<LivenessInterval> liveness_intervals, Hints allocation_hints, const FunctionHints& function_hints, AnnotationTracker annotation_tracker)
{
    LinearScanLists maintainance_lists(liveness_intervals, allocation_hints);

    while(!maintainance_lists.unhandled_empty())
    {
        maintainance_lists.update_lists();
        LivenessInterval current = maintainance_lists.get_next_interval_to_assign();

        variant_free_allocation free_allocation = try_allocate_free(AllocateFree(maintainance_lists, current, allocation_hints, annotation_tracker));

        if(std::holds_alternative<FullFreeAllocation>(free_allocation))
        {
            current = current.with_hard_register_number(std::get<FullFreeAllocation>(free_allocation).m_hard_register_number);
            maintainance_lists.add_to_active(current);
            continue;
        }
        else if(std::holds_alternative<PartialFreeAllocation>(free_allocation))
        {
            uint32_t free_pos = std::get<PartialFreeAllocation>(free_allocation).m_free_pos;
            uint32_t split_position = find_optimal_split_position(current.get_use_point_before_exclusive(free_pos).value(), free_pos, function_hints);
            SplitInterval split_intervals = current.split(split_position);

            maintainance_lists.add_to_active(split_intervals.interval_before_split_position.value().with_hard_register_number(std::get<PartialFreeAllocation>(free_allocation).m_hard_register_number));

            if(split_intervals.interval_fully_in_memory.has_value())
            {
                maintainance_lists.add_to_handled(split_intervals.interval_fully_in_memory.value());
            }
            if(split_intervals.interval_after_split_position.has_value())
            {
                uint32_t parent_virtual_register = current.get_virtual_register();
                uint32_t child_virtual_register = split_intervals.interval_after_split_position.value().get_virtual_register();
                annotation_tracker.split(parent_virtual_register, child_virtual_register, split_position);
                allocation_hints.split(parent_virtual_register, child_virtual_register, split_position);

                maintainance_lists.add_to_unhandled(split_intervals.interval_after_split_position.value());
            }
            continue;
        }

        //allocate blocked
        variant_blocked_allocation blocked_allocation = allocate_blocked(AllocateBlocked(maintainance_lists, current, allocation_hints, annotation_tracker));
        
        if(std::holds_alternative<FullBlockedAllocation>(blocked_allocation))
        {
            current = current.with_hard_register_number(std::get<FullBlockedAllocation>(blocked_allocation).m_hard_register_number);
            maintainance_lists.add_to_active(current);
        }
        else if(std::holds_alternative<PartialBlockedAllocation>(blocked_allocation))
        {
            uint32_t block_pos = std::get<PartialBlockedAllocation>(blocked_allocation).m_split_pos;
            uint32_t split_position = find_optimal_split_position(current.get_use_point_before_exclusive(block_pos).value(), block_pos, function_hints);

            SplitInterval split_intervals = current.split(split_position);

            maintainance_lists.add_to_active(split_intervals.interval_before_split_position.value().with_hard_register_number(std::get<PartialBlockedAllocation>(blocked_allocation).m_hard_register_number));

            if(split_intervals.interval_fully_in_memory.has_value())
            {
                maintainance_lists.add_to_handled(split_intervals.interval_fully_in_memory.value());
            }
            if(split_intervals.interval_after_split_position.has_value())
            {
                uint32_t parent_virtual_register = current.get_virtual_register();
                uint32_t child_virtual_register = split_intervals.interval_after_split_position.value().get_virtual_register();
                annotation_tracker.split(parent_virtual_register, child_virtual_register, split_position);
                allocation_hints.split(parent_virtual_register, child_virtual_register, split_position);

                maintainance_lists.add_to_unhandled(split_intervals.interval_after_split_position.value());
            }
        }

        
        //split and spill intersection active and inactive intervals for reg, this only works here when the case NoBlockedAllocation does not occurr
        std::vector<LivenessInterval> active_intersecting_intervals = maintainance_lists.get_intersecting_active(current);
        for(const auto& active_intersecting_interval: active_intersecting_intervals)
        {
            uint32_t split_position = find_optimal_split_position(active_intersecting_interval.get_use_point_before_exclusive(current.get_start_id()).value(), current.get_start_id(), function_hints);
            SplitInterval split_intervals = active_intersecting_interval.split(split_position);

            maintainance_lists.add_to_active(split_intervals.interval_before_split_position.value().with_hard_register_number(active_intersecting_interval.get_hard_register()));

            if(split_intervals.interval_fully_in_memory.has_value())
            {
                maintainance_lists.add_to_handled(split_intervals.interval_fully_in_memory.value());
            }
            if(split_intervals.interval_after_split_position.has_value())
            {
                uint32_t parent_virtual_register = active_intersecting_interval.get_virtual_register();
                uint32_t child_virtual_register = split_intervals.interval_after_split_position.value().get_virtual_register();
                annotation_tracker.split(parent_virtual_register, child_virtual_register, split_position);
                allocation_hints.split(parent_virtual_register, child_virtual_register, split_position);

                maintainance_lists.add_to_unhandled(split_intervals.interval_after_split_position.value());
            }

        }


        std::vector<LivenessInterval> inactive_intersecting_intervals = maintainance_lists.get_intersecting_inactive(current);
        for(const auto& inactive_intersecting_interval: inactive_intersecting_intervals)
        {
            uint32_t split_position = find_optimal_split_position(inactive_intersecting_interval.get_use_point_before_exclusive(current.get_start_id()).value(), current.get_start_id(), function_hints);
            SplitInterval split_intervals = inactive_intersecting_interval.split(split_position);

            maintainance_lists.add_to_active(split_intervals.interval_before_split_position.value().with_hard_register_number(inactive_intersecting_interval.get_hard_register()));

            if(split_intervals.interval_fully_in_memory.has_value())
            {
                maintainance_lists.add_to_handled(split_intervals.interval_fully_in_memory.value());
            }
            if(split_intervals.interval_after_split_position.has_value())
            {
                uint32_t parent_virtual_register = inactive_intersecting_interval.get_virtual_register();
                uint32_t child_virtual_register = split_intervals.interval_after_split_position.value().get_virtual_register();
                annotation_tracker.split(parent_virtual_register, child_virtual_register, split_position);
                allocation_hints.split(parent_virtual_register, child_virtual_register, split_position);

                maintainance_lists.add_to_unhandled(split_intervals.interval_after_split_position.value());
            }

        }

    }

    maintainance_lists.finalize();
    return maintainance_lists.emit_handled();
}

std::optional<uint32_t> select_free_critical_hard_register(const LinearScanLists& maintenance_lists, const AnnotationTracker& annotation_tracker, const std::vector<uint32_t>& free_pos)
{
    std::optional<uint32_t> free_critical_hard_reg_num = std::nullopt;
    
    //get free critical register with highest free pos
    auto critical_hard_reg_nums_with_free_pos = std::views::zip(std::views::iota(size_t{0}), free_pos)
                                            | std::views::filter([](const auto& t) {return std::get<1>(t) != 0;})
                                            | std::views::filter([&maintenance_lists, &annotation_tracker](const auto& t)
                                            {
                                                std::optional<uint32_t> virtual_register_last_assigned_to_physical_register = maintenance_lists.get_virtual_register_of_physical_register(std::get<0>(t));
                                                if(!virtual_register_last_assigned_to_physical_register.has_value())
                                                {
                                                    return false; // a hard register that was never assigned has no critical annotation
                                                }
                                                return annotation_tracker.last_annotation_of_register_is_critical(virtual_register_last_assigned_to_physical_register.value());
                                            });

    auto it_critical_hard_register_with_highest_free_pos = std::ranges::max_element(critical_hard_reg_nums_with_free_pos, [](const auto& lhs, const auto& rhs){ return std::get<1>(lhs) < std::get<1>(rhs);});
                              
    if(it_critical_hard_register_with_highest_free_pos != critical_hard_reg_nums_with_free_pos.end())
    {
        free_critical_hard_reg_num = std::get<0>(*it_critical_hard_register_with_highest_free_pos);
    }

    return free_critical_hard_reg_num;
}


uint32_t get_free_register(const LivenessInterval& current, const AnnotationTracker& annotation_tracker, const LinearScanLists& maintenance_lists, const std::vector<uint32_t>& free_pos)
{

    uint32_t optimal_hard_register_number = std::distance(free_pos.cbegin(), std::max_element(free_pos.cbegin(), free_pos.cbegin() + R7));

    //no restrictions, free to assign register we want

    //if current interval is not critical (i.e. its first annotation) we try to assign a free critical register (i.e. a free register whose last annotation was critical), this will remove a critical annotation from the register state

    if(!annotation_tracker.first_annotation_of_register_is_critical(current.get_virtual_register()))
    {
        std::optional<uint32_t> free_critical_register_number = select_free_critical_hard_register(maintenance_lists, annotation_tracker, free_pos); 
        if(free_critical_register_number.has_value())
        {
            return free_critical_register_number.value();
        }
    }

    //from now on we know current is critical
    //we do not check if a free critical register violates PINI and assign this free register rather than the optimal:
    /*
        if a free critical + violating register exists and we choose the optimal one -> we have to we have to insert a overwrite instruction
        if a free critical + violating register exists and we choose the optimal one where multiple create the leakage: whe have to insert multiple overwrite instructions
        if a free critical + violating register exists and we choose one of the free critical -> we still have to insert a overwrite instruction bc with transition + vertical we get still leakage but have chosen suboptimal
    
    */


    return optimal_hard_register_number;
}

uint32_t find_optimal_split_position(const uint32_t lower_bound_exclusive, const uint32_t upper_bound_exclusive, const FunctionHints& function_hints)
{
    //optimal spit position:
    //try to move out loops
    //try to split at block boundaries, block boundary is the last instruction number -> split position will be even
    //if neither is possible -> split position will be odd, move split position as close to last use point as possible

    auto block_boundaries_within_bounds = function_hints.m_bb_header_id_to_loop_depth | std::views::filter([lower_bound_exclusive, upper_bound_exclusive](const auto& t){return (std::get<0>(t) > lower_bound_exclusive) && (std::get<0>(t) < upper_bound_exclusive);});

    if(block_boundaries_within_bounds.empty())
    {
        return lower_bound_exclusive + 1;
    }

    return std::get<0>(*std::ranges::min_element(block_boundaries_within_bounds, [](const auto& lhs, const auto& rhs){return std::get<1>(lhs) < std::get<1>(rhs);}));

}



std::vector<uint32_t> generate_free_pos(AllocateFree data)
{
    std::vector<uint32_t> free_pos(NUM_HARD_REGISTERS_ARMV6, UINT32_MAX); //if split, current must be split (at optimal position) BEFORE value in free_pos
    for(const auto& active_interval: data.m_maintenance_lists.get_active())
    {
        free_pos.at(active_interval.get_hard_register()) = 0;
    }

    for(const auto& inactive_interval: data.m_maintenance_lists.get_inactive())
    {
        std::optional<uint32_t> intersection_point = data.m_current.intersection_with(inactive_interval);
        if(!intersection_point.has_value())
        {
            continue;
        }
        if(data.m_hints.is_fixed(inactive_interval.get_virtual_register()))
        {
            for(uint32_t hard_register_number = 0; hard_register_number < NUM_CALLER_SAFED_REGISTERS; ++hard_register_number)
            {
                free_pos.at(hard_register_number) = std::min(free_pos.at(hard_register_number), inactive_interval.get_end_id());
            }    

            if(data.m_annotation_tracker.any_annotation_of_register_is_critical(data.m_current.get_virtual_register()))
            {
                for(uint32_t hard_register_number = NUM_CALLER_SAFED_REGISTERS; hard_register_number < NUM_HARD_REGISTERS_ARMV6; ++hard_register_number)
                {
                    free_pos.at(hard_register_number) = std::min(free_pos.at(hard_register_number), inactive_interval.get_end_id());
                }   
            }

            uint32_t hard_register_number = data.m_hints.get_fixed_hard_register_number(inactive_interval.get_virtual_register());
            free_pos.at(hard_register_number) = std::min(free_pos.at(hard_register_number), intersection_point.value());
        }
        else
        {
            free_pos.at(inactive_interval.get_hard_register()) = std::min(free_pos.at(inactive_interval.get_hard_register()), intersection_point.value());
        }
    }

    return free_pos;
}

std::optional<uint32_t> try_get_free_register_from_hints(const LivenessInterval& current, const Hints& hints, const LinearScanLists& maintenance_lists)
{

    std::optional<uint32_t> free_register_from_hints = std::nullopt;

    //if interval requires specific hard register we have no choice but to give the interval this hard register
    if(hints.is_fixed(current.get_virtual_register()))
    {
        free_register_from_hints = hints.get_fixed_hard_register_number(current.get_virtual_register());
    }
    else if(hints.is_input(current.get_virtual_register()))
    {
        free_register_from_hints = hints.get_input_hard_register_number(current.get_virtual_register());
    }
    //if the current interval has a partner register it would like to have this register but this is not a requirenment
    else if(hints.has_partner_hint(current.get_virtual_register()))
    {
        //only move instructions have register hints => if the destination is critical then the source must be critical as well
        //if destination critical => source critical => use partner regsiter => no harmful transition bc its just a mov
        //if destination non-critical => source non-critical => if we can find a free critical register we can remove a critical annotation from the register file for free => drawback: can not later remove the mov instruction; if we would use the same register as the source then we can remove the mov instruction however we then have to introduce a mov instruction to remove the critical annotation => actually we dont save anything

        //we check if the partner register is available and if so we assign it

        uint32_t partner_virtual_register_number = hints.get_partner_virtual_register_number_at(current.get_virtual_register(), current.get_start_use_point());

        if(maintenance_lists.handled_contains(partner_virtual_register_number))
        {
            free_register_from_hints = maintenance_lists.get_from_handled(partner_virtual_register_number).get_hard_register();
        }
        else if(maintenance_lists.inactive_contains(partner_virtual_register_number))
        {
            free_register_from_hints = maintenance_lists.get_from_inactive(partner_virtual_register_number).get_hard_register();
        }
        
    }

    return free_register_from_hints;

}

variant_free_allocation try_allocate_free(const AllocateFree& data)
{

    std::vector<uint32_t> free_pos = generate_free_pos(data);

    std::optional<uint32_t> opt_free_register_number = try_get_free_register_from_hints(data.m_current, data.m_hints, data.m_maintenance_lists);

    if(!opt_free_register_number.has_value())
    {
        opt_free_register_number = get_free_register(data.m_current, data.m_annotation_tracker, data.m_maintenance_lists, free_pos);
    }

    uint32_t free_register_number = opt_free_register_number.value();

    if(free_pos.at(free_register_number) == 0)
    {
        return NoFreeAllocation();
    }
    else if(data.m_current.fully_after(free_pos.at(free_register_number)))
    {
        return FullFreeAllocation(free_register_number);
    }
    else
    {
        return PartialFreeAllocation(free_register_number, free_pos.at(free_register_number));
    }

}

std::vector<uint32_t> generate_use_pos(const AllocateBlocked& data)
{
    std::vector<uint32_t> use_pos(NUM_HARD_REGISTERS_ARMV6, UINT32_MAX);

    for(const auto& active_interval: data.m_maintenance_lists.get_active())
    {

        if(data.m_hints.is_fixed(active_interval.get_virtual_register()))
        {
            continue;
        }

        std::optional<uint32_t> use_point_after = active_interval.get_use_point_after_inclusive(data.m_current.get_start_id());
        if(use_point_after.has_value())
        {
            use_pos.at(active_interval.get_hard_register()) = std::min(use_pos.at(active_interval.get_hard_register()), use_point_after.value());
        }
    }

    for(const auto& inactive_interval: data.m_maintenance_lists.get_inactive())
    {
        if(data.m_hints.is_fixed(inactive_interval.get_virtual_register()))
        {
            continue;
        }

        std::optional<uint32_t> intersection_point = data.m_current.intersection_with(inactive_interval);
        if(!intersection_point.has_value())
        {
            continue;
        }

        std::optional<uint32_t> use_point_after = inactive_interval.get_use_point_after_inclusive(data.m_current.get_start_id());
        if(use_point_after.has_value())
        {
            use_pos.at(inactive_interval.get_hard_register()) = std::min(use_pos.at(inactive_interval.get_hard_register()), use_point_after.value());
        }
    }

    //we are never allowed in unoptimized ARMv6 to allocate the stack pointer R7
    use_pos.at(R7) = 0;

    return use_pos;
}

std::vector<uint32_t> generate_block_pos(const AllocateBlocked& data)
{
    std::vector<uint32_t> block_pos(NUM_HARD_REGISTERS_ARMV6, UINT32_MAX);

    for(const auto& active_interval: data.m_maintenance_lists.get_active())
    {
        if(data.m_hints.is_fixed(active_interval.get_virtual_register()))
        {
            block_pos.at(active_interval.get_hard_register()) = 0;
        }
    }

    for(const auto& inactive_interval: data.m_maintenance_lists.get_inactive())
    {
        if(!data.m_hints.is_fixed(inactive_interval.get_virtual_register()))
        {
            continue;
        }

        std::optional<uint32_t> intersection_point = data.m_current.intersection_with(inactive_interval);
        if(!intersection_point.has_value())
        {
            continue;
        }

        block_pos.at(inactive_interval.get_hard_register()) = std::min(block_pos.at(inactive_interval.get_hard_register()), intersection_point.value());
        
    }
    
    //we are never allowed in unoptimized ARMv6 to allocate the stack pointer R7
    block_pos.at(R7) = 0;

    return block_pos;
}

uint32_t get_blocked_register(const LinearScanLists& maintenance_lists, const AnnotationTracker& annotation_tracker, const LivenessInterval& current, const std::vector<uint32_t>& use_pos)
{
    //optimal register is the one with highest use pos
    uint32_t optimal_hard_register_number = std::distance(use_pos.cbegin(), std::max_element(use_pos.cbegin(), use_pos.cbegin() + R7));
    
    std::optional<uint32_t> optimal_virtual_register_number = maintenance_lists.get_virtual_register_of_physical_register(optimal_hard_register_number);
    assert(optimal_virtual_register_number.has_value());

    //check if the interval associated with the hard register is critical
    if(!annotation_tracker.any_annotation_of_register_is_critical(optimal_virtual_register_number.value()))
    {
        return optimal_hard_register_number;
    }
    
    //optimal is critical, we try to avoid it by searching for a suboptimal non-critical hard register
    uint32_t first_use_pos_of_current = current.get_start_use_point();

    //get non-critical register with highest use pos
    auto non_critical_hard_reg_nums_with_use_pos_view = std::views::zip(std::views::iota(size_t{0}), use_pos)
                                            | std::views::filter([first_use_pos_of_current](const auto& t) {return std::get<1>(t) > first_use_pos_of_current;})
                                            | std::views::filter([&maintenance_lists, &annotation_tracker](const auto& t)
                                            {
                                                std::optional<uint32_t> virtual_register_last_assigned_to_physical_register = maintenance_lists.get_virtual_register_of_physical_register(std::get<0>(t));
                                                assert(virtual_register_last_assigned_to_physical_register.has_value());
                                                return !annotation_tracker.any_annotation_of_register_is_critical(virtual_register_last_assigned_to_physical_register.value());
                                            });

    std::vector<std::tuple<size_t, uint32_t>> non_critical_hard_reg_nums_with_use_pos;
    std::ranges::copy(non_critical_hard_reg_nums_with_use_pos_view, std::back_inserter(non_critical_hard_reg_nums_with_use_pos));

    std::ranges::sort(non_critical_hard_reg_nums_with_use_pos.begin(), non_critical_hard_reg_nums_with_use_pos.end(), [](const auto& lhs, const auto& rhs){return std::get<1>(lhs) > std::get<1>(rhs);});

    if(!non_critical_hard_reg_nums_with_use_pos.empty())
    {
        return std::get<0>(non_critical_hard_reg_nums_with_use_pos.at(0));
    }

    return optimal_hard_register_number;
}

variant_blocked_allocation allocate_blocked(const AllocateBlocked& data)
{
    std::vector<uint32_t> use_pos = generate_use_pos(data);
    std::vector<uint32_t> block_pos = generate_block_pos(data);

    uint32_t blocked_register = get_blocked_register(data.m_maintenance_lists, data.m_annotation_tracker, data.m_current, use_pos);
    if(use_pos.at(blocked_register) < data.m_current.get_start_use_point())
    {
        assert(false);
    }
    else if(block_pos.at(blocked_register) > data.m_current.get_end_id())
    {

        return FullBlockedAllocation(blocked_register);
    }
    else
    {

        return PartialBlockedAllocation(blocked_register, block_pos.at(blocked_register));
    }
}
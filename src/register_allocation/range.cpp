#include "../../inc/register_allocation/range.hpp"

Range::Range(uint32_t from, uint32_t to): m_from(from), m_to(to)
{

}

uint32_t Range::get_from() const
{
    return this->m_from;
}

uint32_t Range::get_to() const
{
    return this->m_to;
}

bool Range::overlaps(const Range r) const
{
    if(this->get_to() == r.get_from())
    {
        return true;
    }
    return false;
}

bool Range::covers(const uint32_t p) const
{
    return (this->m_from <= p) && (p < this->m_to);
}


void Range::set_from(uint32_t f)
{
    this->m_from = f;
}

void Range::set_to(uint32_t t)
{
    this->m_to = t;
}
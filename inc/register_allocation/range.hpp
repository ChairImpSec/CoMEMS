#ifndef RANGE_HPP
#define RANGE_HPP

#include <stdint.h>

class Range
{
    public:
        Range(uint32_t from, uint32_t to);
        uint32_t get_from() const;
        uint32_t get_to() const;
        bool overlaps(const Range r) const;
        void set_from(uint32_t f);
        void set_to(uint32_t t);
        bool covers(const uint32_t p) const;
    private:
        uint32_t m_from; //start is inclusive
        uint32_t m_to;   //end is exclusive
};

#endif
#ifndef SCA_CONFIG_HPP
#define SCA_CONFIG_HPP

#include <stdint.h>

enum class MASKING_TYPE
{
    BOOLEAN,
    ARITHMETIC
};

struct ScaConfig
{
    uint32_t m_order;
    MASKING_TYPE m_masking_type;
};


#endif
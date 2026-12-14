#include <cstdint>

#define FLOAT_BITS(value) (*(const std::uint32_t *)&(value))

std::uint32_t macro_sign(float value)
{
    return FLOAT_BITS(value) >> 31;
}

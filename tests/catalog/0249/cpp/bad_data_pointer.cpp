#include <cstdint>

std::uint32_t pointer_exponent(const float &value)
{
    return (*reinterpret_cast<const std::uint32_t *>(&value) >> 23) & 0xFFU;
}

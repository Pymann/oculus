#include <cstdint>

std::uint32_t integer_bits(const std::int32_t &value)
{
    return *reinterpret_cast<const std::uint32_t *>(&value) >> 31;
}

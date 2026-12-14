#include <cstdint>
#include <limits>

template <unsigned Bit>
std::uint32_t good_flag()
{
    static_assert(Bit < std::numeric_limits<std::uint32_t>::digits, "bit out of range");
    return std::uint32_t{1U} << Bit;
}

std::uint32_t good_flags()
{
    return good_flag<0U>() | good_flag<31U>();
}

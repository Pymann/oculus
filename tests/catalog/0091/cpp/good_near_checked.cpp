#include <cstdint>
#include <limits>

std::uint32_t checked_scale(std::uint32_t value, unsigned amount)
{
    constexpr unsigned digits = std::numeric_limits<std::uint32_t>::digits;
    return (amount < digits) ? (value << amount) : 0U;
}

#include <cstdint>

std::uint32_t compound_shift(std::uint32_t value, bool clear)
{
    if (clear) {
        value >>= 32U;
    }
    return value;
}

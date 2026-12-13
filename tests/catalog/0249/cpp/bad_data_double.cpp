#include <cstdint>
#include <cstring>

std::uint64_t double_mantissa(double value)
{
    std::uint64_t bits = 0U;
    std::memcpy(&bits, &value, sizeof bits);
    return bits & 0x000FFFFFFFFFFFFFULL;
}

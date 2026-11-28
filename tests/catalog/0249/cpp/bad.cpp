#include <cstdint>
#include <cstring>

bool negative(float value)
{
    std::uint32_t bits;
    std::memcpy(&bits, &value, sizeof bits);
    return (bits & 0x80000000U) != 0U;
}

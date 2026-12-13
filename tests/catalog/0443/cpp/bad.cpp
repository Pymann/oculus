#include <cstdint>

std::uint8_t low_byte()
{
    std::int32_t value = 300;
    return static_cast<std::uint8_t>(value);
}

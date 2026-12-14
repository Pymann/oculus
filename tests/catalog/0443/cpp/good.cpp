#include <cstdint>

std::uint8_t low_byte(std::int32_t value)
{
    if ((value >= 0) && (value <= 255)) {
        return static_cast<std::uint8_t>(value);
    }
    return 0U;
}

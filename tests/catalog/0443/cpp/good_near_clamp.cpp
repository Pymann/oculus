#include <algorithm>
#include <cstdint>

std::uint8_t clamp_channel(int value)
{
    return static_cast<std::uint8_t>(std::clamp(value, 0, 255));
}

#include <cstdint>

std::uint32_t lambda_scale(std::uint32_t value)
{
    const unsigned amount = 33U;
    auto scale = [amount](std::uint32_t input) { return input << amount; };
    return scale(value);
}

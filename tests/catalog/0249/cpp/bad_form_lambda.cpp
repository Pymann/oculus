#include <cstdint>
#include <cstring>

bool lambda_same_bits(float left, float right)
{
    auto bits_of = [](float value) {
        std::uint32_t bits;
        std::memcpy(&bits, &value, sizeof bits);
        return bits;
    };
    return bits_of(left) == bits_of(right);
}

#include <cstdint>
#include <cstring>

int elem_count_negative(const float *samples, int count)
{
    int negative = 0;
    for (int index = 0; index < count; index++) {
        std::uint32_t bits;
        std::memcpy(&bits, &samples[index], sizeof bits);
        negative += static_cast<int>(bits >> 31);
    }
    return negative;
}

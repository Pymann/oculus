#include <cstdint>

std::uint64_t lambda_sum_bits(const double *values, int count)
{
    auto bits = [](double value) {
        return *reinterpret_cast<std::uint64_t *>(&value);
    };
    std::uint64_t sum = 0;
    for (int index = 0; index < count; ++index) {
        sum += bits(values[index]);
    }
    return sum;
}

#include <cstddef>

unsigned byte_sum(const double &value)
{
    const unsigned char *bytes = reinterpret_cast<const unsigned char *>(&value);
    unsigned sum = 0U;
    for (std::size_t index = 0U; index < sizeof value; ++index) {
        sum += bytes[index];
    }
    return sum;
}

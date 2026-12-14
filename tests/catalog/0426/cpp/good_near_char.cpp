#include <cstddef>

unsigned int char_checksum(const double &value)
{
    const unsigned char *bytes = reinterpret_cast<const unsigned char *>(&value);
    unsigned int sum = 0;
    for (std::size_t index = 0; index < sizeof value; ++index) {
        sum += bytes[index];
    }
    return sum;
}

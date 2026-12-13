#include <cstring>

float plain_bits_to_float(unsigned int word)
{
    float value;
    std::memcpy(&value, &word, sizeof value);
    return value;
}

#include <stddef.h>

unsigned int char_checksum(double value)
{
    const unsigned char *bytes = (const unsigned char *)&value;
    unsigned int sum = 0;
    size_t index;
    for (index = 0; index < sizeof value; ++index) {
        sum += bytes[index];
    }
    return sum;
}

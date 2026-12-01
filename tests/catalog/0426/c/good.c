#include <string.h>

float bits_to_float(unsigned int word)
{
    float value;
    memcpy(&value, &word, sizeof value);
    return value;
}

unsigned char low_byte(const unsigned int *word)
{
    return *(const unsigned char *)word;
}

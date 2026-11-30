#include <stdbool.h>

int mix(int signed_value, bool flag, unsigned int bits)
{
    int a = flag + 1;
    int b = signed_value & 0x0F;
    unsigned int c = -bits;
    return a + b + (int)c;
}

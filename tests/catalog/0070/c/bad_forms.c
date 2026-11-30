#include <stdbool.h>

enum colour { RED, GREEN };

unsigned int forms(int number, bool flag, enum colour shade, unsigned int bits, char letter)
{
    unsigned int a = bits << number;
    int b = shade + 1;
    int c = 1 << 4;
    unsigned int d = bits | flag;
    int e = ~number;
    unsigned int f = bits ^ letter;
    bits <<= -1;
    return a + (unsigned int)(b + c + e) + d + f + bits;
}

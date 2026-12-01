#include <stdint.h>

struct packed { unsigned int low : 12; };

float forms(uint16_t small, uint8_t left, uint8_t right, struct packed bits, float scale)
{
    float a = small;                 /* 16 bits fit */
    float b = left + right;          /* essentially uint8_t */
    float c = bits.low;              /* 12-bit field */
    float d = scale * 1000000;       /* constant fits */
    return a + b + c + d;
}

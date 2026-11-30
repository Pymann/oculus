#include <stdint.h>

char digit(int value);

int32_t forms(uint32_t count, int32_t step, char letter)
{
    uint32_t next = count + 1U;           /* same width */
    int32_t far = step * 2;               /* same width */
    int32_t gap = letter - 'a';           /* character arithmetic */
    uint32_t mixed = count + (uint32_t)gap;
    return far + (int32_t)(next + mixed);
}

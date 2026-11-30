#include <stdint.h>

int has_bit(uint64_t mask, unsigned int index)
{
    return (((uint64_t)1 << index) & mask) != 0U;   /* the constant is cast to the wide type */
}

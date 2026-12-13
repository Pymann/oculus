#include <limits.h>
#include <stdint.h>

static unsigned word_bits(void)
{
    return (unsigned)(sizeof(uint32_t) * CHAR_BIT);
}

uint32_t helper_top(void)
{
    return (uint32_t)1U << word_bits();
}

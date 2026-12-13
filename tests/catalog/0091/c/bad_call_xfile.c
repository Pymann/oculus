#include <stdint.h>

unsigned xfile_word_bits(void);

uint32_t xfile_top(void)
{
    return (uint32_t)1U << xfile_word_bits();
}

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

uint32_t *make(uint32_t count)
{
    return malloc(count * sizeof(uint32_t));   /* 32-bit count: fits in size_t */
}

void hex(char *target, const char *table, uint32_t value)
{
    (void)memcpy(target, &table[(value & 0xFFU) * 2U], 2U);
}

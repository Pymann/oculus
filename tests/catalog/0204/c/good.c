#include <string.h>

void clear(void)
{
    char small[8];
    char large[16] = { 0 };
    (void)memcpy(small, large, sizeof small);
    (void)small;
}

void zero(int *items, size_t count)
{
    (void)memset(items, 0, count * sizeof items[0]);   /* size not known: not reported */
}

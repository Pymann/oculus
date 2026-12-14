#include <stdlib.h>

static size_t clamp_size(size_t value, size_t high)
{
    return (value < high) ? value : high;
}

void *clamp_buffer(size_t requested)
{
    size_t count = clamp_size(requested, 1024U);
    return malloc(count * 64U);
}

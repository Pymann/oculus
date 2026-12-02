#include <stdlib.h>

void *table(size_t count, size_t size)
{
    return malloc(count * size);
}

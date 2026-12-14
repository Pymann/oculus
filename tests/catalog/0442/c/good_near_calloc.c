#include <stdlib.h>

void *calloc_table(size_t count, size_t size)
{
    return calloc(count, size);   /* calloc checks the product itself */
}

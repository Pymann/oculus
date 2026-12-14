#include <stdlib.h>

static void *wrap_alloc(size_t bytes)
{
    return malloc(bytes);
}

void *wrap_matrix(size_t rows, size_t columns)
{
    size_t bytes = rows * columns;
    return wrap_alloc(bytes);
}

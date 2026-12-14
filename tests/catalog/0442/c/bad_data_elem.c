#include <stddef.h>

int elem_row_start(const int *table, size_t row, size_t stride)
{
    return table[row * stride];
}

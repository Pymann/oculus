#include <stddef.h>

static const size_t elem_sizes[3] = { 16U, 64U, 0U };

int elem_scratch(void)
{
    int total = 0;
    int index;
    for (index = 0; index < 3; index++) {
        int scratch[elem_sizes[index]];
        scratch[0] = index;
        total += scratch[0];
    }
    return total;
}

#include <stddef.h>

static const size_t elem_good_sizes[3] = { 16U, 64U, 128U };

int elem_good_scratch(void)
{
    int total = 0;
    int index;
    for (index = 0; index < 3; index++) {
        int scratch[elem_good_sizes[index]];
        scratch[0] = index;
        total += scratch[0];
    }
    return total;
}

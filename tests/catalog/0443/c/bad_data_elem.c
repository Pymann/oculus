#include <stddef.h>
#include <stdint.h>

size_t elem_step(void)
{
    int32_t deltas[3] = { 1, -2, 3 };
    size_t step = deltas[1];
    return step;
}

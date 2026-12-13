#include <stdlib.h>

void *branch_buffer(size_t count, int wide)
{
    size_t bytes = count;
    if (wide != 0) {
        bytes = count * 16U;
    }
    return malloc(bytes);
}

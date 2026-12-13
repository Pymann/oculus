#include <stdlib.h>

void *shift_blocks(size_t count)
{
    return malloc(count << 4);
}

#include <stdlib.h>
#include <string.h>

size_t branch_fill(size_t count, int zeroed)
{
    unsigned char *block;
    size_t total = 0;
    if (zeroed != 0) {
        block = calloc(count, 1U);
    } else {
        block = malloc(count);
        (void)memset(block, 0xFF, count);
    }
    for (size_t index = 0; index < count; ++index) {
        total += block[index];
    }
    free(block);
    return total;
}

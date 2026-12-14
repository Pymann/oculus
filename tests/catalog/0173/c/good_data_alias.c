#include <stdlib.h>

void alias_walk(size_t count)
{
    char *start = malloc(count + 1U);
    char *cursor = start;
    if (start == NULL) {
        return;
    }
    while (count-- > 0U) {
        *cursor++ = 'x';
    }
    *cursor = '\0';
    free(start);     /* the start of the block, not the cursor */
}

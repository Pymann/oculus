#include <stdlib.h>

void loop_zero(size_t count)
{
    char *cursor = malloc(count + 1U);
    if (cursor == NULL) {
        return;
    }
    do {
        *cursor = '\0';
        cursor++;
    } while (count-- > 0U);
    free(cursor);
}

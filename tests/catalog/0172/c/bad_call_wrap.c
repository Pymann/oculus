#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void *checked_malloc(size_t size)
{
    void *block = malloc(size);
    if (block == NULL) {
        abort();
    }
    return block;
}

size_t wrap_count_upper(const char *text)
{
    size_t count = 0U;
    char *copy = checked_malloc(strlen(text) + 1U);
    (void)strcpy(copy, text);
    for (const char *at = copy; *at != '\0'; at++) {
        count += ((*at >= 'A') && (*at <= 'Z')) ? 1U : 0U;
    }
    return count;
}

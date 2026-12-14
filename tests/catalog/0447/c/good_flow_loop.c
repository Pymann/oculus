#include <stdlib.h>
#include <string.h>

size_t loop_rebuild(char *text, size_t rounds)
{
    size_t total = 0U;
    for (size_t round = 0U; round < rounds; round++) {
        free(text);
        text = malloc(8U);
        if (text == NULL) {
            return total;
        }
        (void)strcpy(text, "abc");
        total += strlen(text);
    }
    free(text);
    return total;
}

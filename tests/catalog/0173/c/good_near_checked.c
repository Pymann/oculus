#include <stdlib.h>
#include <string.h>

size_t checked_copy_len(const char *text)
{
    char small[32];
    const size_t size = strlen(text) + 1U;
    char *buffer = (size <= sizeof small) ? small : malloc(size);
    size_t length = 0U;
    if (buffer != NULL) {
        (void)memcpy(buffer, text, size);
        length = strlen(buffer);
    }
    if (buffer != small) {
        free(buffer);
    }
    return length;
}

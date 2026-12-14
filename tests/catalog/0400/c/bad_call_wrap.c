#include <string.h>

size_t wrap_upper(const char *text)
{
    const size_t length = strlen(text);
    char copy[length + 1U];
    (void)memcpy(copy, text, length + 1U);
    return strlen(copy);
}

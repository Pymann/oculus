#include <string.h>

static size_t wrap_length(const char *text)
{
    return strlen(text);
}

size_t wrap_per_char(size_t budget, const char *text)
{
    return budget / wrap_length(text);
}

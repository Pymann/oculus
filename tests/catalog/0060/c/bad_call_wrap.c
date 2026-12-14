#include <string.h>

static size_t text_length(const char *text)
{
    return strlen(text);
}

size_t wrap_name_length(void)
{
    char name[16];
    return text_length(name);
}

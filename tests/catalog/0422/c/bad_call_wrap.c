#include <stdlib.h>
#include <string.h>

static size_t wrap_length(const char *text)
{
    return strlen(text);
}

size_t wrap_home_length(void)
{
    const char *home = getenv("HOME");
    return wrap_length(home);
}

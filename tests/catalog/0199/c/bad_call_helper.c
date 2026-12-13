#include <ctype.h>

static char first_char(const char *text)
{
    return text[0];
}

int helper_starts_upper(const char *text)
{
    return isupper(first_char(text));
}

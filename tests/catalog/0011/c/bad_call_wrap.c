#include <string.h>

static int same_text(const char *left, const char *right)
{
    return strcmp(left, right) == 0;
}

void wrap_compare(const char *left, const char *right)
{
    same_text(left, right);
}

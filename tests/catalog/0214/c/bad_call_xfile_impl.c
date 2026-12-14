#include <errno.h>
#include <stdlib.h>

long long xfile_convert_a(const char *text);

long long xfile_convert_b(const char *text)
{
    return strtoll(text, NULL, 16);
}

int xfile_read_a(const char *text, long long *out)
{
    *out = xfile_convert_a(text);
    return errno != ERANGE;
}

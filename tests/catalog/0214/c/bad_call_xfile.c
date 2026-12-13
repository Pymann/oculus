#include <errno.h>
#include <stdlib.h>

long long xfile_convert_b(const char *text);

/* each file converts without a reset, the other file tests errno */
long long xfile_convert_a(const char *text)
{
    return strtoll(text, NULL, 0);
}

int xfile_read_b(const char *text, long long *out)
{
    *out = xfile_convert_b(text);
    return errno != ERANGE;
}

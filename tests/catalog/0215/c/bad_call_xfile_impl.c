#include <errno.h>
#include <stdlib.h>

unsigned long long xfile_id_a(const char *text);

unsigned long long xfile_id_b(const char *text)
{
    errno = 0;
    return strtoull(text, NULL, 16);
}

unsigned long long xfile_both_b(const char *first, const char *second)
{
    return xfile_id_a(first) ^ xfile_id_a(second);
}

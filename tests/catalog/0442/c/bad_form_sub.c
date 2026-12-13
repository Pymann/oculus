#include <string.h>

void sub_tail(char *target, const char *source, size_t start)
{
    size_t length = strlen(source);
    (void)memcpy(target, source + start, length - start);
}

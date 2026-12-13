#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int not_parsed(const char *text, long long *out)
{
    errno = 0;
    *out = strtoll(text, NULL, 0);
    (void)printf("value %lld\n", *out);
    return !errno;
}

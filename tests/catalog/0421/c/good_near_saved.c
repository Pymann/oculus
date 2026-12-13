#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int saved_limit(const char *text, long long *limit)
{
    char *end = NULL;
    errno = 0;
    *limit = strtoll(text, &end, 0);
    const int error = errno;
    (void)printf("limit text: %s\n", text);
    return ((error == 0) && (end != text) && (*end == '\0')) ? 0 : -1;
}

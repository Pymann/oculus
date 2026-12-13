#include <errno.h>
#include <stdlib.h>

int branch_level(const char *text, int strict, long *level)
{
    char *end = NULL;
    if (strict != 0) {
        errno = 0;
        *level = strtol(text, &end, 10);
        return ((errno == 0) && (end != text) && (*end == '\0')) ? 0 : -1;
    }
    *level = strtol(text, NULL, 10);
    return 0;
}

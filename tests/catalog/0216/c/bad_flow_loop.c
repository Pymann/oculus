#include <errno.h>
#include <stdlib.h>
#include <string.h>

int loop_sum(const char *list, long *sum)
{
    const char *cursor = list;
    char *end = NULL;
    *sum = 0;
    errno = 0;
    for (;;) {
        *sum += strtol(cursor, &end, 10);
        cursor = strchr(end, ',');
        if (cursor == NULL) {
            break;
        }
        ++cursor;
    }
    return (errno == ERANGE) ? -1 : 0;
}

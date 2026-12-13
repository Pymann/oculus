#include <errno.h>
#include <stdlib.h>

/* errno is cleared again before each conversion and tested only at the end */
int loop_parse_all(const char **items, long *values, int count)
{
    int index;
    for (index = 0; index < count; ++index) {
        errno = 0;
        values[index] = strtol(items[index], NULL, 10);
    }
    return errno == 0;
}

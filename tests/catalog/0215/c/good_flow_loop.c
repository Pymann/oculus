#include <errno.h>
#include <stdlib.h>

int loop_parse_all(const char **items, long *values, int count)
{
    int index;
    for (index = 0; index < count; ++index) {
        errno = 0;
        values[index] = strtol(items[index], NULL, 10);
        if (errno != 0) {
            return 0;
        }
    }
    return 1;
}

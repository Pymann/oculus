#include <errno.h>
#include <stdlib.h>

int loop_count_invalid(const char **list, int count)
{
    int invalid = 0;
    int index;
    for (index = 0; index < count; ++index) {
        long value;
        errno = 0;
        value = strtol(list[index], NULL, 10);
        if ((errno != 0) || (value < 0)) {
            invalid++;
        }
    }
    return invalid;
}

#include <errno.h>
#include <stdlib.h>

/* reset once before the loop: the second call sees the first one's errno */
int count_invalid(const char **list, int count)
{
    int invalid = 0;
    int index;
    errno = 0;
    for (index = 0; index < count; ++index) {
        long value = strtol(list[index], NULL, 10);
        if ((errno != 0) || (value < 0)) {
            invalid++;
        }
    }
    return invalid;
}

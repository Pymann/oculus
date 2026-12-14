#include <errno.h>
#include <stddef.h>
#include <stdlib.h>

size_t loop_read_list(const char *text, long values[], size_t capacity)
{
    size_t count = 0;
    const char *cursor = text;
    char *end = NULL;
    while ((count < capacity) && (*cursor != '\0')) {
        errno = 0;
        const long value = strtol(cursor, &end, 10);
        if ((end == cursor) || (errno == ERANGE)) {
            break;
        }
        values[count] = value;
        ++count;
        cursor = (*end == ',') ? end + 1 : end;
    }
    return count;
}

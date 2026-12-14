#include <stddef.h>
#include <stdlib.h>

size_t loop_parse_list(const char *text, long values[], size_t capacity)
{
    size_t count = 0;
    const char *cursor = text;
    char *end = NULL;
    while ((count < capacity) && (*cursor != '\0')) {
        values[count] = strtol(cursor, &end, 10);
        if (end == cursor) {
            break;
        }
        ++count;
        cursor = (*end == ',') ? end + 1 : end;
    }
    return count;
}

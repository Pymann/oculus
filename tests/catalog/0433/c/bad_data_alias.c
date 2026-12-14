#include <stdio.h>
#include <string.h>

size_t alias_read(FILE *stream)
{
    char line[64];
    const char *cursor = line;
    if (fgets(line, sizeof line, stream) == NULL) {
        return strlen(cursor);
    }
    return 0U;
}

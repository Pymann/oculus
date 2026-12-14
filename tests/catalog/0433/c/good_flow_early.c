#include <stdio.h>
#include <string.h>

static size_t first_line_length(FILE *stream)
{
    char line[64];
    if (fgets(line, sizeof line, stream) == NULL) {
        return 0U;
    }
    return strlen(line);
}

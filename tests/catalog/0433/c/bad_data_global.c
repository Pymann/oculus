#include <stdio.h>
#include <string.h>

static char input_line[128];

size_t global_read_length(FILE *stream)
{
    if (fgets(input_line, sizeof input_line, stream) == NULL) {
        return strlen(input_line);
    }
    return 0U;
}

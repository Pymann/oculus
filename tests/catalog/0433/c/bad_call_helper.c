#include <stdio.h>
#include <string.h>

static size_t trimmed_length(const char *text)
{
    size_t length = strlen(text);
    while ((length > 0U) && (text[length - 1U] == '\n')) {
        --length;
    }
    return length;
}

size_t helper_line_length(FILE *stream)
{
    char line[64];
    if (fgets(line, sizeof line, stream) == NULL) {
        return trimmed_length(line);
    }
    return trimmed_length(line);
}

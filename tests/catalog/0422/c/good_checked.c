#include <stdio.h>
#include <stdlib.h>

static void check_memory(const void *memory)
{
    if (memory == NULL) {
        fputs("out of memory\n", stderr);
        exit(1);
    }
}

char *grow(char *line, size_t size)
{
    line = realloc(line, size);
    check_memory(line);
    line[0] = '\0';
    return line;
}

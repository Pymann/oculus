#include <stdio.h>

static int count_until_blank(FILE *stream)
{
    fpos_t start;
    int count = 0;
    int next;
    if (fgetpos(stream, &start) != 0) {
        return -1;
    }
    for (next = getc(stream); (next != EOF) && (next != '\n'); next = getc(stream)) {
        ++count;
    }
    (void)fsetpos(stream, &start);
    return count;
}

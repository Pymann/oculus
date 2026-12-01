#include <errno.h>
#include <stdio.h>

int write_line(FILE *stream, const char *line)
{
    (void)fputs(line, stream);
    (void)printf("written\n");
    return errno == 0;
}

#include <stdio.h>

#define READ_LINE(buffer, stream) fgets((buffer), (int)sizeof (buffer), (stream))

void macro_echo(FILE *stream)
{
    char line[80];
    if (READ_LINE(line, stream) == NULL) {
        (void)puts(line);
    }
}

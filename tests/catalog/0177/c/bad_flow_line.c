#include <stdio.h>

int line_shutdown(FILE *stream)
{
    int first = fclose(stream);
    int second = fclose(stream);
    return first | second;
}

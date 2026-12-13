#include <stdio.h>

int elem_read_pair(FILE *stream, char pair[2])
{
    pair[0] = (char)fgetc(stream);
    pair[1] = (char)fgetc(stream);
    return (pair[0] != EOF) && (pair[1] != EOF);
}

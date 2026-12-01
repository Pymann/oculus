#include <stdio.h>

FILE *create_once(const char *path)
{
    return fopen(path, "wx");   /* fails if the file exists */
}

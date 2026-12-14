#include <errno.h>
#include <stdlib.h>

typedef long (*converter)(const char *, char **, int);

long fptr_number(const char *text)
{
    converter convert = strtol;
    long value = convert(text, NULL, 10);
    if (errno == ERANGE) {
        return 0;
    }
    return value;
}

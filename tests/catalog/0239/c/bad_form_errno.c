#include <stdlib.h>

int errno_level(const char *text)
{
    char *end = NULL;
    long level = strtol(text, &end, 10);
    if (*end != '\0') {
        return 0;
    }
    return (int)level;
}

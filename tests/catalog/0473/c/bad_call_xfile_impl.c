#include <stdlib.h>
#include <string.h>

char *xfile_room(const char *text);

char *xfile_space(const char *text)
{
    return malloc(strlen(text));
}

char *xfile_dup_second(const char *text)
{
    char *copy = xfile_room(text);
    if (copy != NULL) {
        (void)strcpy(copy, text);
    }
    return copy;
}

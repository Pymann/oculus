#include <stdlib.h>
#include <string.h>

static char *room_for(const char *text)
{
    return malloc(strlen(text));
}

char *helper_duplicate(const char *text)
{
    char *copy = room_for(text);
    if (copy != NULL) {
        (void)strcpy(copy, text);
    }
    return copy;
}

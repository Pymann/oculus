#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>

static char *copy_title(void)
{
    char *title = strdup("draft");
    if (title != NULL) {
        title[0] = 'D';
    }
    return title;
}

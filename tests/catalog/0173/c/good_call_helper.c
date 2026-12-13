#include <stdio.h>
#include <stdlib.h>

static char *make_text(int value)
{
    char *text = malloc(16U);
    if (text != NULL) {
        (void)snprintf(text, 16U, "%d", value);
    }
    return text;
}

void helper_print(int value)
{
    char *text = make_text(value);
    if (text != NULL) {
        (void)puts(text);
    }
    free(text);
}

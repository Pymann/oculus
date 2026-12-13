#include <stdio.h>
#include <stdlib.h>

static char *format_number(int value)
{
    static char text[16];
    (void)snprintf(text, sizeof text, "%d", value);
    return text;
}

void helper_show(int value)
{
    char *text = format_number(value);
    (void)puts(text);
    free(text);
}

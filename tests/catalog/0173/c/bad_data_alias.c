#include <stdio.h>
#include <stdlib.h>

void alias_print(int value)
{
    char text[16];
    char *out = text;
    (void)snprintf(out, sizeof text, "%d", value);
    (void)puts(out);
    free(out);
}

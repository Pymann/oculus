#include <stdio.h>

int param_format(int value, char **text)
{
    char buffer[32];
    int written = snprintf(buffer, sizeof buffer, "%d", value);
    *text = buffer;
    return written;
}

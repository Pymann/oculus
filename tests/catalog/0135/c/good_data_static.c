#include <stdio.h>

const char *static_format(int value)
{
    static char buffer[32];
    (void)snprintf(buffer, sizeof buffer, "%d", value);
    return buffer;
}

int *static_counter(void)
{
    static int counter;
    counter++;
    return &counter;
}

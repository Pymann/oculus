#include <stdio.h>
#include <stdlib.h>

int noreturn_first(int *values, int corrupt)
{
    if (corrupt) {
        free(values);
        (void)fputs("corrupt data\n", stderr);
        abort();
    }
    return values[0];
}

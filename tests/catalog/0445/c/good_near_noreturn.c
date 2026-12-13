#include <stdio.h>
#include <stdlib.h>

static _Noreturn void noreturn_stop(const char *what)
{
    fprintf(stderr, "%s\n", what);
    exit(EXIT_FAILURE);
}

int noreturn_per_item(int total, int count)
{
    if (count <= 0) {
        noreturn_stop("no items");
    }
    return total / count;
}

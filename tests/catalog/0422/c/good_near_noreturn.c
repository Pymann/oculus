#include <stdio.h>
#include <stdlib.h>

static _Noreturn void noreturn_fail(const char *what)
{
    fprintf(stderr, "cannot allocate %s\n", what);
    exit(EXIT_FAILURE);
}

double *noreturn_vector(size_t count)
{
    double *values = calloc(count, sizeof *values);
    if (values == NULL) {
        noreturn_fail("vector");
    }
    values[0] = 1.0;
    return values;
}

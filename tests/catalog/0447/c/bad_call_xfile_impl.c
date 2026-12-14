#include <stdlib.h>

void xfile_dispose_a(int *values);

void xfile_dispose_b(double *values)
{
    free(values);
}

int xfile_last_a(int *values)
{
    xfile_dispose_a(values);
    return values[0];
}

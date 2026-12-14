#include <stdlib.h>

void xfile_dispose_b(double *values);

void xfile_dispose_a(int *values)
{
    free(values);
}

double xfile_last_b(double *values)
{
    xfile_dispose_b(values);
    return values[0];
}

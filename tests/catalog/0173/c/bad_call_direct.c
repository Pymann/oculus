#include <stdlib.h>

double *direct_grow(size_t count)
{
    double samples[4] = { 0.0, 0.0, 0.0, 0.0 };
    return realloc(samples, count * sizeof samples[0]);
}

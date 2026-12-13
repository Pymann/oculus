#include <stdlib.h>

double *alias_pair(double **aligned_out, size_t count)
{
    double *aligned = aligned_alloc(64U, 512U);
    double *plain = malloc(64U * sizeof *plain);
    double *bigger = NULL;
    *aligned_out = aligned;
    if (plain != NULL) {
        bigger = realloc(plain, count * sizeof *plain);
    }
    return bigger;
}

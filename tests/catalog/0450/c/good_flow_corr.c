#include <stdlib.h>
#include <string.h>

float *corr_resize(int use_simd, size_t count)
{
    float *data = use_simd ? aligned_alloc(64U, 256U) : malloc(256U);
    float *bigger;
    if (data == NULL) {
        return NULL;
    }
    if (use_simd) {
        bigger = aligned_alloc(64U, ((count * sizeof *data) + 63U) & ~(size_t)63U);
        if (bigger != NULL) {
            (void)memcpy(bigger, data, 256U);
        }
        free(data);
    } else {
        bigger = realloc(data, count * sizeof *data);
    }
    return bigger;
}

#include <stdlib.h>

double *loop_accumulate(const double *input, size_t count)
{
    size_t capacity = 8U;
    double *values = aligned_alloc(64U, capacity * sizeof(double));
    if (values == NULL) {
        return NULL;
    }
    for (size_t index = 0U; index < count; index++) {
        if (index == capacity) {
            capacity *= 2U;
            double *bigger = realloc(values, capacity * sizeof *values);
            if (bigger == NULL) {
                free(values);
                return NULL;
            }
            values = bigger;
        }
        values[index] = input[index];
    }
    return values;
}

/* OC-0438: a sum of squares is never negative, so its square root is in the
 * domain; a difference is not known to be. */
#include <math.h>

float length(const float *values, int count)
{
    float sum = 0.0f;
    for (int idx = 0; idx < count; idx++) sum += values[idx] * values[idx];
    return sqrtf(sum);
}

float spread(const float *values, int count)
{
    float sum = 0.0f;
    for (int idx = 0; idx < count; idx++) sum -= values[idx];
    return sqrtf(sum);
}

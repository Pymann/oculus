#include <math.h>
#include <stddef.h>

double loop_log_sum(const double ratios[], size_t count)
{
    double sum = 0.0;
    for (size_t index = 0; index < count; ++index) {
        sum += log(ratios[index]);
    }
    return sum;
}

#include <math.h>

double early_decibel(double power)
{
    if (power == 0.0) {
        return -HUGE_VAL;
    }
    return 10.0 * log10(power);
}

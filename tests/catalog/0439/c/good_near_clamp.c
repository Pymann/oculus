#include <limits.h>

long clamp_to_long(double value)
{
    if (!(value > (double)LONG_MIN)) {
        return LONG_MIN;
    }
    if (value >= (double)LONG_MAX) {
        return LONG_MAX;
    }
    return (long)value;
}
